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

a = 35#头的数量
b = 94#脚的数量
feet = b-2*a #假设全部是鸡，余下的脚的数量
rabbits = a / 2#兔的数量等于余下的脚数/2
chicken = feet-rabbits 
print("鸡的数量 = %d," % chicken, "兔的数量 = %d" % 
rabbits) 

import time
flag = int(time.time())
seconds = flag % 60 #当前秒数 = 总秒数对60取余
flag = flag // 60 #总分钟 = 总秒数整除60
minute = flag % 60 #当前分钟 = 总分钟对60取余
flag = flag // 60 #总小时 = 总分钟整除60
hour = flag % 24#当前小时 = 总小时对24取余
print("现在是格林威治时间",hour,"时",minute,"分",\
seconds,"秒,","1970年1月1日零时到现在经过了",flag,"秒.")

num = int(input("请输入一个三位整数: ")) 
p = 10
a = int(((num%p)+p)%p)#“模夹模”结构防止出现负数的情况
num /= p#除10，模10以此取出每一位
b = int(((num%p)+p)%p)
num /= 10
c = int(((num%p)+p)%p)
print(f"这个数的百位数是：{c}这个数的十位数是：{b}这个数的个位数是：{a}") 
a = float(input("请输入摄氏温度: "))
b = (9 / 5) * a + 32
print(f"{a} 度摄氏温度转换为华氏温度为 {b:.2f} 度。")
"""
def calc(year):
    # 生肖列表，按余数 0~11 排列：猴、鸡、狗、猪、鼠、牛、虎、兔、龙、蛇、马、羊
    animals = ["猴", "鸡", "狗", "猪", "鼠", "牛", "虎", "兔", "龙", "蛇", "马", "羊"]
    index = year % 12
    return animals[index]
input = input("请输入你的出生年份：")
year = eval(input)        # eval处理整数输入
ret = calc(year)          # 调用生肖函数
print(f"{year}年出生的人的生肖是：{ret}")


