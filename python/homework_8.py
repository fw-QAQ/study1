# i = 1
# while i+1:
#     if i > 4:
#         print("%d" % i)
#         i += 1
#         break
#     print("%d" % i)
#     i += 1
#     i += 1
# def main():
#     s = [12,-4,32,-36,12,6,-6]
#     s_max,s_sum = 0,0
#     for i in range(len(s)):
#         s_sum += s[i]
#         if s_sum >= s_max:
#             s_max =s_sum
#         elif s_sum < 0:
#             s_sum = 0
#     print(s_max)
# main()
a = float(input("请输入你得体重（千克）："))
b = float(input("请输入你得身高（米）："))
ret =  a/(b*b)
if ret < 18:
    print("超轻")
elif ret<25:
    print("标准")
elif ret < 27:
    print("超重")
else:
    print("肥胖")