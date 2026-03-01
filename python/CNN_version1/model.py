import torch
import torch.nn as nn

#这里先写一个VGG基本的板块，做一次3x3的卷积，并用pad=1填充保证尺寸大小不变
class ConvBNReLU(nn.Module):
    def __init__(self, in_ch: int, out_ch: int):
        super().__init__()
        self.conv = nn.Conv2d(in_ch, out_ch, kernel_size=3, stride=1, padding=1, bias=False)
        self.bn = nn.BatchNorm2d(out_ch)
        self.relu = nn.ReLU(inplace=True)

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        return self.relu(self.bn(self.conv(x)))

#相当于ResNet里面的block板块
def make_stage(in_ch: int, out_ch: int, num_convs: int) -> nn.Sequential:
    layers = []
    #因为第一层负责升通道，后面层只做特征提取。
    #第一个是输入通道是 in_ch，而输出通道要变成 out_ch而之后的几层都要保持通道数不变，
    #所以这里把第一层通道列出来，单独进行变换
    layers.append(ConvBNReLU(in_ch, out_ch))
    #因为已经变过第一层了所以接下来还剩下n-1层
    #因为VGG网络的特点就是内通道固定，靠堆叠增加深度与表达能力。
    for _ in range(num_convs - 1):
        layers.append(ConvBNReLU(out_ch, out_ch))

    layers.append(nn.MaxPool2d(kernel_size=2, stride=2)) #最后进行最大池化完成空间压缩
    return nn.Sequential(*layers)#依次执行这一堆层


class VGGLite_my(nn.Module):

    def __init__(self, num_classes: int = 101, dropout_p: float = 0.3):
        super().__init__()
        self.stage1 = make_stage(3,64,2)   
        self.stage2 = make_stage(64,128,2)   
        self.stage3 = make_stage(128,256,3)   
        self.stage4 = make_stage(256,512,3)   
        self.stage5 = make_stage(512,512,3)   

        #因为原版的VGG是转到25088再进行两次全连接后再输出
        #但是因为我这个项目的数据集少容易过拟合，并且我的电脑显存少
        # 而原版参数量25088×4096都快接近1个多亿了（显卡不能承受之重）
        # 所以我选择还是使用原来的结尾
        self.gap = nn.AdaptiveAvgPool2d((1, 1))  
        #这里多写了一个判断语句 如果 dropout_p > 0，就创建一个 Dropout 层否则就什么也不做
        #这样接下来我如果要做对比试验就不需要手动关Dropout
        # 之前做对比实验忘记改有的参数导致要重做真的折磨！
        self.dropout = nn.Dropout(p=dropout_p) if dropout_p > 0 else nn.Identity()
        self.fc = nn.Linear(512, num_classes)       
    def forward(self, x: torch.Tensor) -> torch.Tensor:
        x = self.stage1(x)
        x = self.stage2(x)
        x = self.stage3(x)
        x = self.stage4(x)
        x = self.stage5(x)

        x = self.gap(x)
        x = torch.flatten(x, 1)  
        x = self.dropout(x)
        x = self.fc(x)
        return x


if False:
 class BasicBlock_noSE(nn.Module):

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
        
        self.bn2 = nn.BatchNorm2d(out_channels)      #这里进行恒等映射时如果步长不为 1或者 输入输出通道数不一致，就对其进行一次卷积,使得其通道数一致
        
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
        #这个是新加的
        #SE只作用在残差的主分支上，而不对shortcut进行操作，最大程度保持信息直通，更稳定

        out = out + self.shortcut(x)#先进行残差链接再截断
        out = self.relu(out)
        return out
 class BasicBlockSE(nn.Module):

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
        
        self.bn2 = nn.BatchNorm2d(out_channels)      #这里进行恒等映射时如果步长不为 1或者 输入输出通道数不一致，就对其进行一次卷积,使得其通道数一致
        self.se = SEBlock(out_channels, reduction=32)#主分支第二个卷积输出通道就是 out_channels，SE 的 channels 要和这里的保持一致
        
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
        #这个是新加的
        #SE只作用在残差的主分支上，而不对shortcut进行操作，最大程度保持信息直通，更稳定
        out = self.se(out)

        out = out + self.shortcut(x)#先进行残差链接再截断
        out = self.relu(out)
        return out

#这个是新加的
#
 class SEBlock(nn.Module):
    def __init__(self, channels: int, reduction: int = 16):
        super().__init__()
        hidden = max(1, channels // reduction)  # 防止C很小时变成0

        #先全局平均池化
        self.gap = nn.AdaptiveAvgPool2d(1)

        #先做两层全连接，对每个输入动态生成权重，最后调用sigmoid 得到一个(0,1) 之间的权重
        #这样子可以让模型学习“哪些通道组合”更像某些类别，从而给它们更高权重
        #而中间层C/r减少参数、降低过拟合，同时强迫模型学到更本质的特征
        self.fc1 = nn.Linear(channels, hidden, bias=True)
        self.relu = nn.ReLU(inplace=True)
        self.fc2 = nn.Linear(hidden, channels, bias=True)
        self.sigmoid = nn.Sigmoid()

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        b, c, _, _ = x.shape

        #先全局平均池化，接着值保留前两项，变成一个(b,c)形式的向量
        s = self.gap(x).view(b, c)

        #先做两层全连接，对每个输入动态生成权重，最后调用sigmoid 得到一个(0,1) 之间的权重
        w = self.fc2(self.relu(self.fc1(s)))
        w = self.sigmoid(w) 

        #最后进行一次广播，把整个数据变换回（B，C，H，W）的形式
        w = w.view(b, c, 1, 1)
        return x * w

 class ResNetLite_my(nn.Module):
     def __init__(self, num_classes=101):#定义有哪些层
        super().__init__()
        
        #先对数据进行初始化完成一次卷积到池化的过程
        self.conv1 = nn.Conv2d(3, 64, kernel_size=7, stride=2, padding=3, bias=False)
        self.bn1 = nn.BatchNorm2d(64)
        self.relu = nn.ReLU(inplace=True)
        self.maxpool = nn.MaxPool2d(kernel_size=3, stride=2, padding=1)

        
        #因为我们最后要得到输出为512个通道的格式（我应该没理解错吧）
        self.block1 = BasicBlock_noSE(64,128,stride = 1)
        self.block2 = BasicBlockSE(128,256,stride = 2)
        self.block3 = BasicBlockSE(256,512,stride = 2)
        
        #最后进行一次GAP后再进行全连接这样可以完全符合项目的要求
        self.gap = nn.AdaptiveAvgPool2d((1, 1))
        self.dropout = nn.Dropout(p=0.3)#随机把 512 个特征中的约 30% 置零，抑制头过拟合，强化了学习能力
        self.fc = nn.Linear(512, num_classes)#把 512 维特征映射到 101 个类别分数
     
     def forward(self, x: torch.Tensor) -> torch.Tensor:#前向传播函数，规定数据怎么经过这些层
         x = self.relu(self.bn1(self.conv1(x)))
         x = self.maxpool(x)

         x = self.block1(x)
         x = self.block2(x)
         x = self.block3(x) 
         x = self.gap(x)             
         x = torch.flatten(x, 1)  #调用 flatten把 (32, 512, 1, 1) 拉平成 (32, 512)
         x = self.dropout(x)
         x = self.fc(x)              
         return x
pass