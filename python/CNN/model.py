import torch
import torch.nn as nn

#这里写一个标准残差块
class BasicBlock(nn.Module):

    def __init__(self, in_channels: int, out_channels: int, stride: int = 1):
        super().__init__()

        self.conv1 = nn.Conv2d(
            in_channels, out_channels,
            kernel_size=3, stride=stride, padding=1, bias=False
        )#第一次卷积，归一化之后再进行截断
        self.bn1 = nn.BatchNorm2d(out_channels)
        self.relu = nn.ReLU(inplace=True)

        self.conv2 = nn.Conv2d(
            out_channels, out_channels,
            kernel_size=3, stride=1, padding=1, bias=False
        )
        self.bn2 = nn.BatchNorm2d(out_channels)#这里进行恒等映射时如果步长不为 1或者 输入输出通道数不一致，就对其进行一次卷积,使得其通道数一致
        if stride != 1 or in_channels != out_channels:
            self.shortcut = nn.Sequential(
            nn.Conv2d(in_channels,out_channels,
                       kernel_size=1, stride=stride, bias=False), #这里不需要padding就没有写默认为0
                       nn.BatchNorm2d(out_channels))
        else:
               self.shortcut = nn.Identity()

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        out = self.relu(self.bn1(self.conv1(x)))
        out = self.bn2(self.conv2(out))
        out = out + self.shortcut(x)#先进行残差链接再截断
        out = self.relu(out)
        return out
class ResNetLite_my(nn.Module):
     def __init__(self, num_classes=101):#定义有哪些层
        super().__init__()
        #先对数据进行初始化完成一次卷积到池化的过程
        self.conv1 = nn.Conv2d(3, 64, kernel_size=7, stride=2, padding=3, bias=False)
        self.bn1 = nn.BatchNorm2d(64)
        self.relu = nn.ReLU(inplace=True)
        self.maxpool = nn.MaxPool2d(kernel_size=3, stride=2, padding=1)
       #因为我们最后要得到输出为512个通道的格式（我应该没理解错吧）
        self.block1 = BasicBlock(64,128,stride = 1)
        self.block2 = BasicBlock(128,256,stride = 2)
        self.block3 = BasicBlock(256,512,stride = 2)
        #最后进行一次GAP后再进行全连接这样可以完全符合项目的要求
        self.gap = nn.AdaptiveAvgPool2d((1, 1))
        self.fc = nn.Linear(512, num_classes)#把 512 维特征映射到 101 个类别分数
     def forward(self, x: torch.Tensor) -> torch.Tensor:#前向传播函数，规定数据怎么经过这些层
         x = self.relu(self.bn1(self.conv1(x)))
         x = self.maxpool(x)

         x = self.block1(x)
         x = self.block2(x)
         x = self.block3(x) 
         print("before GAP:", x.shape)
         x = self.gap(x)             
         x = torch.flatten(x, 1)  #调用 flatten把 (32, 512, 1, 1) 拉平成 (32, 512)
         x = self.fc(x)              
         return x
def shape_test():
    model = ResNetLite_my(num_classes=101)
    x = torch.randn(32, 3, 224, 224)

    x = model.relu(model.bn1(model.conv1(x)))
    print("After conv1:", x.shape)      # (32,64,112,112)
    x = model.maxpool(x)
    print("After maxpool:", x.shape)    # (32,64,56,56)

    x = model.block1(x)
    print("After block1:", x.shape)     # (32,128,28,28)
    x = model.block2(x)
    print("After block2:", x.shape)     # (32,256,14,14)
    x = model.block3(x)
    print("After block3 (before GAP):", x.shape)  # (32,512,14,14)

    x = model.gap(x)
    print("After GAP:", x.shape)        # (32,512,1,1)
    x = torch.flatten(x, 1)
    x = model.fc(x)
    print("After FC:", x.shape)         # (32,101)
shape_test()