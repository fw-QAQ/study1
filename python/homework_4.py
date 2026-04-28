"""
s1 = [1,3,'5','7',True]
s1.append('False')
del s1[-2]
print("s1=",s1)
s2 = []
s2.extend(['a','b'])
s2.append(['c','d'])
print("s2=",s2)


lst=[23,56,8,900,24]
lst.remove(8)
lst.append(30)
lst.insert(1,22)
lst.extend([66,90])
lst.pop(2)
lst.pop( )
lst.sort( )
lst.reverse( )
print(lst)

lst=[23,56,8,900,24]
print(lst.index(8))
print(lst.count(8))
print(len(lst))
print(max(lst))
print(sum(lst))
print(min(lst))

lst=[23,56,8,900,24]
print(lst[-2])
print(lst[1:4])
print(lst[::2])
print(lst[::-1])

a = []
ret = []
for i in range(100000):
    while(i != 0 ):
        x = i % 10
        a.append(x)
        i /= 10
    left = 0
    right = len(a) - 1
    flag = True
    while(left <= right):
        if(a[left] != a[right]):
            flag = False
            break
        left += 1
        right -= 1
    if(flag):
        ret.append(i)
    a = []
print(ret)

ret = []
for i in range(100000):        
    s = str(i)                
    if s == s[::-1]:           
        ret.append(i)
print(ret)


lst = [i for i in range(10)]

flag = lst[0]
for i in range(len(lst) - 1):
    lst[i] = lst[i + 1]

lst[-1] = flag
print(lst)

a = [1,7,6,4,5,9,9,9]
max_val = max(a)
ret = [i for i, v in enumerate(a) if v == max_val]
print(ret)
i = 0
j = 0
ret = 10000
while i < 30:
    while j < 365:
        ret = ret *(0.0005)+ret
        j += 1
    i += 1
    j = 0

print(ret)

a = [i for i in range(10)]
ret = []
for num in a:
    if(ret.count(num) == 0):
        ret.append(num)
print(ret)

matrix = [[i + j for j in range(1, 7)] for i in range(1, 9)]
for row in matrix:
    print(row)
"""
import numpy as np
matrix = np.random.randint(0, 21, size=(6, 12))
print(matrix)
