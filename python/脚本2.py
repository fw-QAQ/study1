from pathlib import Path
import json
from PIL import Image

# ===== 配置（按你实际路径）=====
ROOT = Path(r"D:/study/data/yolo")
SPLITS = ["train", "val", "test"]  # test 可选
CLASS_NAMES = [
    "building", "ship", "vehicle", "prefabricated-house", "well",
    "cable-tower", "pool", "landslide", "cultivation-mesh-cage", "quarry"
]
OUT_DIR = ROOT / "coco_annotations"
# ==============================

def yolo_line_to_coco_bbox(line, w, h):
    cls, xc, yc, bw, bh = line.split()
    cls = int(cls)
    xc, yc, bw, bh = map(float, (xc, yc, bw, bh))

    # YOLO normalized cxcywh -> pixel xywh
    box_w = bw * w
    box_h = bh * h
    x_min = (xc * w) - box_w / 2
    y_min = (yc * h) - box_h / 2

    # clamp
    x_min = max(0.0, min(x_min, w - 1.0))
    y_min = max(0.0, min(y_min, h - 1.0))
    box_w = max(0.0, min(box_w, w - x_min))
    box_h = max(0.0, min(box_h, h - y_min))

    return cls, [x_min, y_min, box_w, box_h]

def convert_split(split):
    img_dir = ROOT / "images" / split
    lbl_dir = ROOT / "labels" / split

    images = []
    annotations = []
    ann_id = 1
    img_id = 1

    img_paths = sorted(list(img_dir.glob("*.jpg")) + list(img_dir.glob("*.png")) + list(img_dir.glob("*.jpeg")))
    for img_path in img_paths:
        w, h = Image.open(img_path).size
        images.append({
            "id": img_id,
            "file_name": img_path.name,
            "width": w,
            "height": h,
        })

        label_path = lbl_dir / f"{img_path.stem}.txt"
        if label_path.exists():
            txt = label_path.read_text(encoding="utf-8").strip()
            if txt:
                for line in txt.splitlines():
                    cls, bbox = yolo_line_to_coco_bbox(line, w, h)
                    # COCO 常规做法：category_id 从 1 开始
                    category_id = cls + 1
                    area = bbox[2] * bbox[3]
                    annotations.append({
                        "id": ann_id,
                        "image_id": img_id,
                        "category_id": category_id,
                        "bbox": bbox,          # [x,y,w,h] in pixels
                        "area": area,
                        "iscrowd": 0,
                    })
                    ann_id += 1

        img_id += 1

    categories = [{"id": i + 1, "name": n} for i, n in enumerate(CLASS_NAMES)]
    coco = {"images": images, "annotations": annotations, "categories": categories}

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    out_path = OUT_DIR / f"{split}.json"
    out_path.write_text(json.dumps(coco, ensure_ascii=False), encoding="utf-8")
    print(f"✅ Wrote {out_path} | images={len(images)} anns={len(annotations)}")

def main():
    for s in SPLITS:
        convert_split(s)

if __name__ == "__main__":
    main()