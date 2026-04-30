"""
= input("请输入作物名字：")
a = float(input("请输入种植面积（亩）："))
b = float(input("请输入单位面积产量（kg/亩）"))
ret = a * b
print(f"{name}的总产量是{ret:.2f} kg")

a = []
for _ in range(7):
    tmp = float(input())
    a.append(tmp)
ret = float(sum(a)/len(a))
print("总产量:",sum(a),"最高日产量",max(a),"平均日产量%.2f"%ret)
crops = []
n = int(input("请输入要录入的作物数量："))
for i in range(n):
    name = input("作物名称：")
    a = float(input("种植面积（亩）："))
    b = float(input("单位面积产量（kg/亩）："))
    ret = a * b
    if ret >= 5000:
        level = "高产"
    elif ret >= 3000:
        level = "中产"
    else:
        level = "低产"

    
    crop = [ name, a, b, ret, level]
    crops.append(crop)

for crop in crops:
    print(f"{crop[0]}：总产量 {crop[3]:.2f} kg，等级 {crop[4]}")
"""
crops = []
yields = []

    # 输入 5 种作物的名称和总产量
print("请输入 5 种作物的名称和总产量 (kg)：")
for i in range(5):
    name = input(f"第{i+1}种作物名称: ")

    y = float(input(f"{name}的总产量(kg): "))
    crops.append(name)
    yields.append(y)

    # 1. 使用切片输出所有作物名称
print("\n所有作物名称（使用切片 crops[:]）：")
print(crops[:])          # 切片得到整个列表的副本

    # 2. 使用索引与条件判断，找出产量低于 3000 kg 的作物
low_yield_crops = []
for idx in range(len(yields)):        # 通过索引遍历
    if yields[idx] < 3000:            # 条件判断筛选
        low_yield_crops.append(crops[idx])
print("\n总产量低于 3000 kg 的作物：")
if low_yield_crops:
    for crop in low_yield_crops:
         print(crop)
else:
    print("无")
max_index = yields.index(max(yields)) 
print(f"\n总产量最高的作物：{crops[max_index]} ({yields[max_index]} kg)")
