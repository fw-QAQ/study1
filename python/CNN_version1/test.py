import os
import time
import torch
from torch.utils.data import DataLoader
from torchvision import transforms
from torch.utils.tensorboard import SummaryWriter

from mydataset import ImageFolderDataset
from model import VGGLite_my


#一个计算一个batch正确数的函数
def count_correct(logits: torch.Tensor, labels: torch.Tensor) -> int:
    preds = torch.argmax(logits, dim=1)
    correct_count = (preds == labels).sum().item()
    return correct_count


#评估函数
@torch.no_grad()
def evaluate(model, loader, device, writer=None):
    #改为更稳定的eval模式
    model.eval()

    #记录总的正确数和样本数
    total_correct = 0
    total_samples = 0
    
    #这里我原本写的是 for images labels in loader
    #不过我看整个测试集好像不太好弄可视化数据（毕竟只有一次epoch）
    #所以我就设置了一个step用来记录每个batch的累计准确率
    for step, (images, labels) in enumerate(loader, start=1):
        #和前面一样把数据搬到 device
        images = images.to(device, non_blocking=True)
        labels = labels.to(device, non_blocking=True)

        #前向传播
        logits = model(images)

        #统计正确数与样本数
        total_correct += count_correct(logits, labels)
        total_samples += labels.size(0)

        #记录累计 acc 曲线
        if writer is not None:
            running_acc = total_correct / total_samples
            writer.add_scalar("Test/running_acc", running_acc, step)

    #返回最终正确率
    return total_correct / total_samples


def main():
    #设置路径
    test_root = r"D:\study\data\test"
    ckpt_path = r"checkpoints\version_VGG_Lite\best.pth"   

    #选择 device
    device = "cuda" if torch.cuda.is_available() else "cpu"


    #设置 transform（和之前训练是一样的）
    transform = transforms.Compose([
        transforms.Resize((224, 224)),
        transforms.ToTensor(),
        transforms.Normalize(mean=[0.485, 0.456, 0.406],
                             std=[0.229, 0.224, 0.225]),
    ])

    #和之前一样的操作，不过shuffle设置为False，不打乱数据集
    test_ds = ImageFolderDataset(test_root, transform=transform)
    test_loader = DataLoader(
        test_ds,
        batch_size=32,
        shuffle=False,
        num_workers=2,
        pin_memory=True
    )

    #获取类别，创建模型
    num_classes = len(test_ds.class_to_idx)
    model = VGGLite_my(num_classes=num_classes).to(device)

    #加载权重
    state = torch.load(ckpt_path, map_location=device)
    model.load_state_dict(state)

    writer = SummaryWriter(log_dir="./runs/test_VGG_Lite")



    #调用 evaluate 得到 test_acc
    test_acc = evaluate(model, test_loader, device, writer=writer)

    writer.add_scalar("Test/final_acc", test_acc, 0)


    os.makedirs("checkpoints", exist_ok=True)
    with open("checkpoints/version_VGG_Lite/test_result.txt", "w", encoding="utf-8") as f:
        f.write(f"ckpt={ckpt_path}\n")
        f.write(f"test_acc={test_acc}\n")


    writer.close()


if __name__ == "__main__":
    main()