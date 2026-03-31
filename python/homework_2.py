#a=70
#b=55.3
#c=9
#print(a>=60 and b>=60)
#print(a%9+c)
#print((not a<90) or b<60)
#print (not (a<90 and b<60))
#print(0x0310)
#print(0b01111010)
#a = 0x8f
#result = ""
#while a:
#    flag = a & 1          
#    result = str(flag) + result
#    a = a >> 1
#print("0b" + result)
#a = int(input())
#b = int(input())
#c = int(input())
#s = a + b + c
#avg = s / 3
#print("和为：", s)
#print("平均值为：", avg)
#a= (90 - 2 * 30) / 2
#b= 30 - a
#print("鸡有",b, "只")
#print("兔有",a, "只")
#import math
#def area(a, b, c):
#    p = (a + b + c) / 2
#    s = math.sqrt(p * (p - a) * (p - b) * (p - c))
#    return s
#a = float(input())
#b = float(input())
#c = float(input())
#if a + b > c and a + c > b and b + c > a:
#    s = area(a, b, c)
#    print("三角形面积为：", s)
#else:
#    print("输入错误，这三条边不能构成三角形")
if False:
    f = float(input())
    c = 5 / 9 * (f - 32)
    print(c)
    import math

    r = float(input())

    c = 2 * math.pi * r
    s1 = math.pi * r * r
    s2 = 4 * math.pi * r * r

    print(f"圆周长为：{c:.3f}")
    print(f"圆面积为：{s1:.3f}")
    print(f"圆球表面积为：{s2:.3f}")
    mile = float(input())
    km = mile * 1.609
    print(km)
    def length(v, a):
        return v * v / (2 * a)
    v = float(input())
    a = float(input())
    print(length(v, a))
import math
import turtle

x1 = float(input())
y1 = float(input())
x2 = float(input())
y2 = float(input())

d = math.sqrt((x2 - x1) ** 2 + (y2 - y1) ** 2)
print(d)

turtle.penup()
turtle.goto(x1, y1)
turtle.pendown()
turtle.goto(x2, y2)

mx = (x1 + x2) / 2
my = (y1 + y2) / 2

turtle.penup()
turtle.goto(mx, my + 15)
turtle.write(f"{d:.2f}")

turtle.done()