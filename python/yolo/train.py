from pathlib import Path
from ultralytics import YOLO
import time

DATA_YAML = r"D:/study/data/yolo/uav.yaml"
PRETRAINED = r"D:/study/weights/yolov8n.pt"
PROJECT_DIR = "runs_uav"     
RUN_NAME = "yolov8n_version2_1280"
IMGSZ = 1280        #转化后照片大小
EPOCHS = 100        #训练轮数
BATCH = 4          #最开始设置960发IMGZ时候设置为8，不过之后改为1280后为了防止我的显存爆掉就改为4了
DEVICE = 0
WORKERS = 4



def main():
    # 使用预训练权重加载模型
    model = YOLO(PRETRAINED)
    results = model.train(
        data=DATA_YAML,
        task="detect",
        epochs=EPOCHS,
        imgsz=IMGSZ,
        batch=BATCH,
        device=DEVICE,
        workers=WORKERS,
        project=PROJECT_DIR,
        name=RUN_NAME,
        pretrained=True,
        exist_ok=True,  
    )


    save_dir = Path(model.trainer.save_dir)



if __name__ == "__main__":
    main()