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

crops = []
yields = []
print("请输入 5 种作物的名称和总产量 (kg)：")
for i in range(5):
    name = input(f"第{i+1}种作物名称: ")
    y = float(input(f"{name}的总产量(kg): "))
    crops.append(name)
    yields.append(y)
print(crops[:])         
ret = []
for idx in range(len(yields)):        
    if yields[idx] < 3000:          
        ret.append(crops[idx])
print("\n总产量低于 3000 kg 的作物：")
if ret:
    for crop in ret:
         print(crop)
else:
    print("无")
max = yields.index(max(yields)) 
print(f"总产量最高的作物：{crops[max]} ({yields[max]} kg)")
"""
crops = [[[],[]],[[],[]],[[],[]]]
for crop in crops:
    yields = float(input("请输入作物1面积"))
    y = float(input("请输入作物1单位产量: "))
    crop[0].append(yields)
    crop[0].append(y)
    yields = float(input("请输入作物2面积"))
    y = float(input("请输入作物2单位产量: "))
    crop[1].append(yields)
    crop[1].append(y)
total_all = 0
for i in range(3):
    field_total = 0
    for j in range(2):
        area = crops[i][j][0]          
        yields = crops[i][j][1]   
        crop_total = area * yields 
        field_total += crop_total
    print(f"第{i+1}块田的总产量: {field_total:.2f} kg")
    total_all += field_total

print(f"\n所有田块总产量: {total_all:.2f} kg")
print(f"平均每块田总产量: {total_all / 3:.2f} kg")