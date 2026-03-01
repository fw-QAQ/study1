import os
import time
import torch
import torch.nn as nn
from torch.utils.data import DataLoader
from torchvision import transforms
from torch.utils.tensorboard import SummaryWriter
from model import VGGLite_my
from mydataset import ImageFolderDataset
#from model import ResNetLite_my
#因为要保存表现最好的模型，以及保存最后一次训练结果
# 所以就写了这个函数来保存模型检查点
def save_ckpt(model, path: str):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    #递归创建目录。如果目录已存在，不会报错,这样子规避了因为文件夹未创建torch.save因找不到路径而失败的情况
    torch.save(model.state_dict(), path)
    #创建一个字典，包含了模型的所有学习参数，并保存到需要的路径底下


# 计算模型的正确率
def accuracy_top1(logits: torch.Tensor, labels: torch.Tensor) -> float:#传入模型的输出
    preds = torch.argmax(logits, dim=1)                                #取每行最大的分数的位置，作为模型的预测
    correct = (preds == labels).sum().item()                           #将预测与实际标签作比较，把结果累加并转换为普通的数值方便之后进行运算
    return correct / labels.size(0)

#这里把一次训练封装成一个函数，启用了混合精度让 GPU 更快、更省显存
#不过混合精度这部分代码是我后面加上去的，因为我的电脑是笔记本，性能比较差，跑起来有点慢
def train_one_epoch(model, loader, optimizer, criterion, device, use_amp=True):
    #切换到训练模式
    model.train()

    #统计量，对所有样本的 loss，预测对了多少张，累计样本总数进行统计
    #主要是为了之后打印日志做准备
    total_loss = 0.0
    total_correct = 0
    total_samples = 0

    #在我们使用gpu的时候启用AMP，如果是cpu就直接强制关闭
    use_amp = use_amp and (device.type == "cuda")
    scaler = torch.amp.GradScaler(enabled=use_amp)#防止混合精度下梯度消失等问题产生

    #遍历每个 batch
    for images, labels in loader:
        # 数据搬到 device并启用non_blocking，让数据从CPU 拷贝到GPU时可以更快
        images = images.to(device, non_blocking=True)
        labels = labels.to(device, non_blocking=True)

        #清空梯度，防止梯度不同的batch之间出现累加现象，更省内存
        optimizer.zero_grad(set_to_none=True)

        #开启自动混合精度
        with torch.amp.autocast(device_type=device.type, enabled=use_amp):
            logits = model(images)           #向前传播，调用之前写好的函数得到logits
            loss = criterion(logits, labels)  #通过损失函数计算损失

         #optimizer.zero_grad(...)
         #logits = model(images)
         #loss = criterion(logits, labels)
         #loss.backward(); 
         # optimizer.step()
         #这里注释掉的代码是我的原本的代码
         #我这里使用了混合计算一部分计算用 float16，关键部分仍用 float32
         #然后我在网上查的资料告诉我混合精度可能不稳定，所以需要引入GradScaler来保持稳定性


        scaler.scale(loss).backward()#反向传播使用scaler，更新参数,并更新scaler状态，使得下一次训练更稳定
        scaler.step(optimizer)       
        scaler.update()              
        #更新统计量
        
        bs = labels.size(0)             #统计batch数量
        total_loss += loss.item() * bs  #用样本数加权得到累计loss
        total_correct += (torch.argmax(logits, dim=1) == labels).sum().item()
        #得到每张图预测的类别与 labels 比较得到预测是否正确最后累加统计对了多少张
        total_samples += bs

    avg_loss = total_loss / total_samples
    avg_acc = total_correct / total_samples
    return avg_loss, avg_acc                #返回平均训练 loss以及平均训练 accuracy，使得之后可以更为直观的看到每次训练的表现

#这里定义了一个函数用于评估在预测集上面模型的拟合程度
#定义一个装饰器，让整个函数执行时自动关闭梯度跟踪
@torch.no_grad()
def validate(model, 
        loader,
        criterion, 
        device):
    #先设置成设为评估模式，感觉这才是在val集上面最大的区别
    model.eval()

    # 统计变量
    total_loss = 0.0
    total_correct = 0
    total_samples = 0

    for images, labels in loader:
        #与train函数大致相同的思路，把数据搬到 device
        images = images.to(device, non_blocking=True)
        labels = labels.to(device, non_blocking=True)

        # 前向传播并计算loss
        logits = model(images)
        loss = criterion(logits, labels)

        #更新统计量基本上就是和train函数一样的思路
        bs = labels.size(0)
        total_loss += loss.item() * bs
        total_correct += (torch.argmax(logits, dim=1) == labels).sum().item()
        total_samples += bs

    avg_loss = total_loss / total_samples
    avg_acc = total_correct / total_samples
    return avg_loss, avg_acc

#定义主函数，整个训练工作会在这下面进行
def main():
    #设置路径
    train_root = r"D:\study\data\train"
    val_root   = r"D:\study\data\val"
   #根据项目的需求设置参数
    epochs = 80
    batch_size = 32
    lr = 0.01
    new_name = "version_VGG_Lite"
    # 选择设备如果有gpu就用gpu否则用cpu
    device  = torch.device('cuda' if torch.cuda.is_available() else 'cpu')
    writer = SummaryWriter(log_dir=f"./runs/{new_name}")


    #transform = transforms.Compose([
    #transforms.Resize((224,224)),
    #transforms.ToTensor(),#将PIL转换为tensor张量
    #transforms.Normalize(mean=[0.485, 0.456, 0.406],
    #                     std=[0.229, 0.224, 0.225]),
    #])
    
       
    #train_transform = transforms.Compose([
    #transforms.RandomResizedCrop(224, scale=(0.8, 1.0)),用0.8跑完后发现模型欠拟合了，可能该太多了，回调一点
    #随机将一块区域裁剪到原来的95%~100%整个区间，再放大到224
    #以 50% 的概率把图片左右翻转

    #增强之后发现训练集的正确率下降到92%欠拟合，
    #transforms.Resize((224,224)),
    #transforms.ToTensor(),#将PIL转换为tensor张量
    #transforms.Normalize(mean=[0.485, 0.456, 0.406],
                        # std=[0.229, 0.224, 0.225]),
    #])
    #train_transform = transforms.Compose([
    #transforms.Resize(256),#先把图片缩放到256，再裁剪。先把图变“大一点”，再随机取 224 的窗口，等于模拟“目标位置有轻微偏移”。
    #transforms.RandomCrop(224),
    #transforms.RandomHorizontalFlip(p=0.5),
    #transforms.ToTensor(),
    #transforms.Normalize(mean=[0.485, 0.456, 0.406],
     #                    std=[0.229, 0.224, 0.225]),
    #])
    #这里尝试了不同数据增强方式，结果最后的效果都不太好，合理怀疑是本身数据量比较小，进行数据增强后提取特征的能力反而下降了
    val_transform = transforms.Compose([
    transforms.Resize((224,224)),
    transforms.ToTensor(),#将PIL转换为tensor张量
    transforms.Normalize(mean=[0.485, 0.456, 0.406],
                         std=[0.229, 0.224, 0.225]),
    ])
    train_transform = transforms.Compose([
    transforms.Resize((224,224)),
    transforms.ToTensor(),#将PIL转换为tensor张量
    transforms.Normalize(mean=[0.485, 0.456, 0.406],
                         std=[0.229, 0.224, 0.225]),
    ])
    
    
    
    #这里对训练集和验证集进行设置，记载好一共有多少张图、每张图怎么读、标签是什么
    #不过要记得它验证集不参与训练更新，只用来评估泛化能力
    train_ds = ImageFolderDataset(train_root, transform=train_transform)
    val_ds   = ImageFolderDataset(val_root, transform=val_transform)
    num_classes = len(train_ds.class_to_idx)#获取类别数，方便最后确保全连接层输出维度与类别数相等
    
    
    #加载数据集，这里我们加载的是训练集所以就把每个 epoch 都把数据顺序打乱，减少模型过拟合的可能性，提高训练稳定性
    train_loader = DataLoader(train_ds, batch_size=batch_size, shuffle=True,
                          num_workers=2, pin_memory=True)
    #而这里因为是验证集，所以不需要打乱，让验证结果具有可复现性
    val_loader   = DataLoader(val_ds, batch_size=batch_size, shuffle=False,
                          num_workers=2, pin_memory=True)
     
     
     
     #设置好模型，评分标准，以及更新规则
  # model = ResNetLite_my(num_classes=num_classes).to(device)#这里我把输入图片张量变成我们需要的（B，101）的形式，并让它在显卡上跑加快训练速度
    model = VGGLite_my(num_classes=num_classes).to(device)
    criterion = nn.CrossEntropyLoss()#使用项目规定的损失函数
    optimizer = torch.optim.SGD(model.parameters(), lr=lr, momentum=0.9, weight_decay=1e-4)#这里根据反向传播算出来的梯度，去更新模型参数！！！
    #记得学一下东西

    #
    #
    #这里调用CosineAnnealingLR函数学习率衰减更平滑
    scheduler = torch.optim.lr_scheduler.CosineAnnealingLR(
    optimizer, T_max=epochs, eta_min=1e-5
    )
    #
    #


    save_dir = f"checkpoints/{new_name}"#存放模型的位置
    best_val_acc = 0.0#这里用来判断是不是当前最好的模型从而决定是否保存best.path

    #代码修改
    #
    #
    Max = 15#记录不提升的最大值
    num1 = 0#当前已经连续多少个 epoch 没提升
    delta = 5e-4#把“微小波动”当作没提升
    #
    #
    #
    for epoch in range(1, epochs + 1):
        t0 = time.time()
        train_loss, train_acc = train_one_epoch(model, train_loader, optimizer, criterion, device, use_amp=True)
        val_loss, val_acc = validate(model, val_loader, criterion, device)

        sec = time.time() - t0
        print(f"[{epoch:03d}/{epochs}] "
              f"train_loss={train_loss:.4f} train_acc={train_acc:.4f} | "
              f"val_loss={val_loss:.4f} val_acc={val_acc:.4f} | "
              f"time={sec:.1f}s")

        #每一轮都更新确保最后保存的就是最后一个模型
        save_ckpt(model, os.path.join(save_dir, "last.pth"))

        # 比较不同模型的正确率如果有更好的就保存
        #if val_acc > best_val_acc:
        #   best_val_acc = val_acc
        #   save_ckpt(model, os.path.join(save_dir, "best.pth"))
        #   print("最好的模型已经保存", best_val_acc)

        if val_acc > best_val_acc+delta:
            best_val_acc = val_acc
            save_ckpt(model, os.path.join(save_dir, "best.pth"))
            num1 = 0
            print("最好的模型已经保存", best_val_acc)
        else:
             num1 += 1
             print(f"没有提升：b={num1}/{Max}")
        if num1 >= Max:
            print(f"提前在 {epoch}停滞. 最好数值{best_val_acc:.4f}")
            break
        writer.add_scalar("Loss/train", train_loss, epoch)
        writer.add_scalar("Loss/val", val_loss, epoch)
        writer.add_scalar("Acc/train", train_acc, epoch)
        writer.add_scalar("Acc/val", val_acc, epoch)
        writer.add_scalar("LR", optimizer.param_groups[0]["lr"], epoch)
        #
        #
        scheduler.step()#更新学习率
        #
        #

    writer.close()



if __name__ == "__main__":
    main()

#最开始没写这个，结果有了1mol报错所以我去查了一次下，发现在windows里面多进程必须仍在 if __name__ == '__main__': 下面
#否则就会报错