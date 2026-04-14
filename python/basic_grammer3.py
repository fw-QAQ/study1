"""
alist = [1,2,3,4]
print(alist[1:3])
print(alist[:-1])
print(alist[:])
print(alist[1:])

a = [1,2,3,4,5,6,7,8,9,0]
print(a[::2])
print(a[1:-1:3])#当切片范围超出有效值的时候不会报错

a = [1,2,3,4,5,6,7,8,9,0]
for num in a:
    print(num)

a = [1,2,3,4,5,6,7,8,9,0]
for i in range(0,len(a)):
    print(a[i])
a.insert(1,'hello')
print(a)
"""
a = [1,2,3,4,5,6,7,8,9,0]
print(10 in a)
print(10 not in a)
print(a.index(2))
a.pop(1)
a.remove(5)
print(a)