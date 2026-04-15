"""
a = [1,2,3,4]
b = [5,6,7,8]
a = a + b
print(a)

a = [1,2,3,4]
b = [5,6,7,8]
a.extend(b)
print(a)

a = (1,2,3,4,5,6)
b = tuple()
print(type(a))
print(a[1::3])
"""
a = {'id':1,'error':2,'name':3}
b = dict()
print(a)

print('id' in a)
print(a['id'])