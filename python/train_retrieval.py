import argparse
import json
import os
import random
import time
from pathlib import Path

import numpy as np
import torch
import torch.backends.cudnn as cudnn
import torch.nn.functional as F
from torch.utils.data import DataLoader

from blip_official_runtime import (
    RetrievalEvalDataset,
    RetrievalTrainDataset,
    blip_utils,
    build_retrieval_model,
    build_transforms,
    resolve_device,
    save_training_checkpoint,
)


def train_one_epoch(model, data_loader, optimizer, epoch, device, alpha):
    model.train()
    metric_logger = blip_utils.MetricLogger(delimiter="  ")
    metric_logger.add_meter("lr", blip_utils.SmoothedValue(window_size=1, fmt="{value:.6f}"))
    metric_logger.add_meter("loss_itm", blip_utils.SmoothedValue(window_size=1, fmt="{value:.4f}"))
    metric_logger.add_meter("loss_ita", blip_utils.SmoothedValue(window_size=1, fmt="{value:.4f}"))

    for step, (image, caption, idx) in enumerate(metric_logger.log_every(data_loader, 20, f"Train Retrieval Epoch: [{epoch}]")):
        image = image.to(device, non_blocking=True)
        idx = idx.to(device, non_blocking=True)
        alpha_step = alpha if epoch > 0 else alpha * min(1.0, step / max(1, len(data_loader)))
        loss_ita, loss_itm = model(image, caption, alpha=alpha_step, idx=idx)
        loss = loss_ita + loss_itm
        optimizer.zero_grad()
        loss.backward()
        optimizer.step()
        metric_logger.update(loss_itm=loss_itm.item(), loss_ita=loss_ita.item(), lr=optimizer.param_groups[0]["lr"])
    return {k: float(v.global_avg) for k, v in metric_logger.meters.items()}


@torch.no_grad()
def evaluation(model, data_loader, device, k_test):
    model.eval()
    texts = data_loader.dataset.text
    text_bs = 256
    text_ids = []
    text_embeds = []
    text_atts = []
    for i in range(0, len(texts), text_bs):
        text = texts[i: min(len(texts), i + text_bs)]
        text_input = model.tokenizer(
            text,
            padding="max_length",
            truncation=True,
            max_length=35,
            return_tensors="pt",
        ).to(device)
        text_output = model.text_encoder(text_input.input_ids, attention_mask=text_input.attention_mask, mode="text")
        text_embed = F.normalize(model.text_proj(text_output.last_hidden_state[:, 0, :]))
        text_embeds.append(text_embed)
        text_ids.append(text_input.input_ids)
        text_atts.append(text_input.attention_mask)

    text_embeds = torch.cat(text_embeds, dim=0)
    text_ids = torch.cat(text_ids, dim=0)
    text_atts = torch.cat(text_atts, dim=0)
    text_ids[:, 0] = model.tokenizer.enc_token_id

    image_feats = []
    image_embeds = []
    for image, _ in data_loader:
        image = image.to(device)
        image_feat = model.visual_encoder(image)
        image_embed = F.normalize(model.vision_proj(image_feat[:, 0, :]), dim=-1)
        image_feats.append(image_feat)
        image_embeds.append(image_embed)

    image_feats = torch.cat(image_feats, dim=0)
    image_embeds = torch.cat(image_embeds, dim=0)
    sims_matrix = image_embeds @ text_embeds.t()

    score_matrix_i2t = torch.full((len(data_loader.dataset.image), len(texts)), -100.0).to(device)
    for i, sims in enumerate(sims_matrix):
        topk_sim, topk_idx = sims.topk(k=k_test, dim=0)
        encoder_output = image_feats[i].repeat(k_test, 1, 1)
        encoder_att = torch.ones(encoder_output.size()[:-1], dtype=torch.long).to(device)
        output = model.text_encoder(
            text_ids[topk_idx],
            attention_mask=text_atts[topk_idx],
            encoder_hidden_states=encoder_output,
            encoder_attention_mask=encoder_att,
            return_dict=True,
        )
        score = model.itm_head(output.last_hidden_state[:, 0, :])[:, 1]
        score_matrix_i2t[i, topk_idx] = score + topk_sim

    sims_matrix = sims_matrix.t()
    score_matrix_t2i = torch.full((len(texts), len(data_loader.dataset.image)), -100.0).to(device)
    for i, sims in enumerate(sims_matrix):
        topk_sim, topk_idx = sims.topk(k=k_test, dim=0)
        encoder_output = image_feats[topk_idx]
        encoder_att = torch.ones(encoder_output.size()[:-1], dtype=torch.long).to(device)
        output = model.text_encoder(
            text_ids[i].repeat(k_test, 1),
            attention_mask=text_atts[i].repeat(k_test, 1),
            encoder_hidden_states=encoder_output,
            encoder_attention_mask=encoder_att,
            return_dict=True,
        )
        score = model.itm_head(output.last_hidden_state[:, 0, :])[:, 1]
        score_matrix_t2i[i, topk_idx] = score + topk_sim

    return score_matrix_i2t.cpu().numpy(), score_matrix_t2i.cpu().numpy()


def itm_eval(scores_i2t, scores_t2i, txt2img, img2txt):
    ranks = np.zeros(scores_i2t.shape[0])
    for index, score in enumerate(scores_i2t):
        inds = np.argsort(score)[::-1]
        rank = 1e20
        for i in img2txt[index]:
            rank = min(rank, np.where(inds == i)[0][0])
        ranks[index] = rank
    tr1 = 100.0 * len(np.where(ranks < 1)[0]) / len(ranks)
    tr5 = 100.0 * len(np.where(ranks < 5)[0]) / len(ranks)
    tr10 = 100.0 * len(np.where(ranks < 10)[0]) / len(ranks)

    ranks = np.zeros(scores_t2i.shape[0])
    for index, score in enumerate(scores_t2i):
        inds = np.argsort(score)[::-1]
        ranks[index] = np.where(inds == txt2img[index])[0][0]
    ir1 = 100.0 * len(np.where(ranks < 1)[0]) / len(ranks)
    ir5 = 100.0 * len(np.where(ranks < 5)[0]) / len(ranks)
    ir10 = 100.0 * len(np.where(ranks < 10)[0]) / len(ranks)

    tr_mean = (tr1 + tr5 + tr10) / 3
    ir_mean = (ir1 + ir5 + ir10) / 3
    r_mean = (tr_mean + ir_mean) / 2
    return {
        "txt_r1": tr1,
        "txt_r5": tr5,
        "txt_r10": tr10,
        "txt_r_mean": tr_mean,
        "img_r1": ir1,
        "img_r5": ir5,
        "img_r10": ir10,
        "img_r_mean": ir_mean,
        "r_mean": r_mean,
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--image_root", default="data/flickr30k_images", type=str)
    parser.add_argument("--ann_root", default="data/annotations", type=str)
    parser.add_argument(
        "--pretrained",
        default="https://storage.googleapis.com/sfr-vision-language-research/BLIP/models/model_base_retrieval_flickr.pth",
        type=str,
    )
    parser.add_argument("--tokenizer_name", default="bert-base-chinese", type=str)
    parser.add_argument("--output_dir", default="outputs_blip/retrieval_run", type=str)
    parser.add_argument("--device", default="auto", choices=["auto", "cpu", "cuda"], type=str)
    parser.add_argument("--seed", default=42, type=int)
    parser.add_argument("--image_size", default=384, type=int)
    parser.add_argument("--vit", default="base", choices=["base", "large"], type=str)
    parser.add_argument("--batch_size_train", default=8, type=int)
    parser.add_argument("--batch_size_test", default=16, type=int)
    parser.add_argument("--max_epoch", default=6, type=int)
    parser.add_argument("--init_lr", default=1e-5, type=float)
    parser.add_argument("--min_lr", default=0.0, type=float)
    parser.add_argument("--weight_decay", default=0.05, type=float)
    parser.add_argument("--alpha", default=0.4, type=float)
    parser.add_argument("--k_test", default=64, type=int)
    args = parser.parse_args()

    output_dir = Path(args.output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    device = resolve_device(args.device)

    torch.manual_seed(args.seed)
    np.random.seed(args.seed)
    random.seed(args.seed)
    cudnn.benchmark = True

    train_transform, eval_transform = build_transforms(args.image_size)
    train_dataset = RetrievalTrainDataset(
        os.path.join(args.ann_root, "flickr30k_train.json"),
        args.image_root,
        train_transform,
    )
    val_dataset = RetrievalEvalDataset(
        os.path.join(args.ann_root, "flickr30k_val.json"),
        args.image_root,
        eval_transform,
    )
    test_dataset = RetrievalEvalDataset(
        os.path.join(args.ann_root, "flickr30k_test.json"),
        args.image_root,
        eval_transform,
    )

    train_loader = DataLoader(train_dataset, batch_size=args.batch_size_train, shuffle=True, num_workers=4, drop_last=True)
    val_loader = DataLoader(val_dataset, batch_size=args.batch_size_test, shuffle=False, num_workers=4)
    test_loader = DataLoader(test_dataset, batch_size=args.batch_size_test, shuffle=False, num_workers=4)

    model = build_retrieval_model(args.pretrained, args.image_size, args.vit, args.tokenizer_name, device)
    optimizer = torch.optim.AdamW(model.parameters(), lr=args.init_lr, weight_decay=args.weight_decay)

    config = vars(args)
    with open(output_dir / "config.json", "w", encoding="utf-8") as f:
        json.dump(config, f, ensure_ascii=False, indent=2)

    best = 0.0
    start_time = time.time()
    for epoch in range(args.max_epoch):
        blip_utils.cosine_lr_schedule(optimizer, epoch, args.max_epoch, args.init_lr, args.min_lr)
        train_stats = train_one_epoch(model, train_loader, optimizer, epoch, device, args.alpha)
        score_val_i2t, score_val_t2i = evaluation(model, val_loader, device, args.k_test)
        score_test_i2t, score_test_t2i = evaluation(model, test_loader, device, args.k_test)
        val_result = itm_eval(score_val_i2t, score_val_t2i, val_loader.dataset.txt2img, val_loader.dataset.img2txt)
        test_result = itm_eval(score_test_i2t, score_test_t2i, test_loader.dataset.txt2img, test_loader.dataset.img2txt)

        log_stats = {
            "epoch": epoch,
            "train_loss_ita": round(train_stats["loss_ita"], 4),
            "train_loss_itm": round(train_stats["loss_itm"], 4),
            "train_lr": round(train_stats["lr"], 8),
            "val_r_mean": round(val_result["r_mean"], 4),
            "test_r_mean": round(test_result["r_mean"], 4),
            **{f"val_{k}": round(v, 4) for k, v in val_result.items()},
            **{f"test_{k}": round(v, 4) for k, v in test_result.items()},
        }
        with open(output_dir / "log.txt", "a", encoding="utf-8") as f:
            f.write(json.dumps(log_stats, ensure_ascii=False) + "\n")

        save_training_checkpoint(
            str(output_dir / "checkpoint_last.pth"),
            model,
            optimizer,
            epoch,
            config,
            extra={"val_result": val_result, "test_result": test_result},
        )
        if val_result["r_mean"] > best:
            best = val_result["r_mean"]
            save_training_checkpoint(
                str(output_dir / "checkpoint_best.pth"),
                model,
                optimizer,
                epoch,
                config,
                extra={"val_result": val_result, "test_result": test_result},
            )

    elapsed = time.time() - start_time
    print(f"Training time: {elapsed:.1f}s")


if __name__ == "__main__":
    main()
