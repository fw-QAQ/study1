import os
from PIL import Image
import torch
from torch.utils.data import Dataset, DataLoader
from torchvision import transforms
class ImageFolderDataset(Dataset):
    def __init__(self, root_dir, transform=None):#初始化数据集，接收根目录 root_dir 接着用transform来预处理流水线
    
        self.transform = transform
        self.img_paths = []#存储图片路径
        self.labels = []#存储图片标签

        #通过 os.listdir 来遍历根目录下的所有文件夹
        #并使用了os.path.isdir判断该路径是否为一个目录（文件夹）。如果是目录，则保留如果不是则忽略。
        #使用 sorted 排序保证类别顺序一致
        class_names = sorted([d for d in os.listdir(root_dir) if os.path.isdir(os.path.join(root_dir, d))])
        self.class_to_idx = {name: idx for idx, name in enumerate(class_names)}#这里创建了一个字典，将每个类别一一打上整数标签

        # 遍历每个类别文件夹，将图片路径和标签保存在一起
        for name in class_names:
            cls_folder = os.path.join(root_dir, name)
            for fname in os.listdir(cls_folder):
                if fname.lower().endswith(( '.jpg')):#我看好像只有.jpg文件，所以就只写了jpg
                    self.img_paths.append(os.path.join(cls_folder, fname))#将文件夹路径和文件名拼接成完整的文件路径
                    self.labels.append(self.class_to_idx[name])#这里将标签与 img_paths 列表中的图像一一对应

    def __len__(self):
        return len(self.img_paths)#这里求了一下数据集中的总样本数，方便接下来DataLoader计算迭代次数

    def __getitem__(self, idx):
        image = Image.open(self.img_paths[idx]).convert('RGB')#因为要求了是三通道因此选择使用 PIL 打开图片，并强制转换为 RGB 模式
        label = self.labels[idx]
        if self.transform:
            image = self.transform(image)
        return image, label#返回元组，保证这些数据在程序的生命周期里面不会被修改（有点类似Cpp中使用const）
#最开始没写这个，结果有了1mol报错所以我去查了一次下，发现在windows里面多进程必须仍在 if __name__ == '__main__': 下面
#否则就会报错网上给出的原因是 “Windows 使用 spawn 方式创建子进程，需要确保主模块能被安全导入而不重复执行数据加载代码”
if __name__ == "__main__":
    # 只做简单检查：打印数量与类别映射
    root = r"D:\study\data\train"
    ds = ImageFolderDataset(root_dir=root, transform=None)
    print("num_images:", len(ds))
    print("num_classes:", len(ds.class_to_idx))
    print("class_to_idx (前10):", list(ds.class_to_idx.items())[:10])
#话说这种学长应该不会细看吧，我注释写多一点应该没什么问题吧（雾)

