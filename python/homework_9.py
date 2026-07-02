"""
favorite_things = {
'lisa': ['dog', 'flower', 'tea'],
'john': ['toy', 'book'],
'rose': ['cat', 'nature', 'shanghai']
}
for name, favors in favorite_things.items():
    print('\n' + name.title() + " like the following things:")
    for favor in favors:
            print('-' + favor.title(), end=' ')

def f(number):
    h = int(number / 100)
    t = int(number % 100 / 10)
    z = int(number % 10)
    return 100 * z + 10 * t + h
print(f(159))



def f(seq):
    if type(seq) == dict:
        seq = list(seq.values())
    else:
      seq = list(seq)
    x = seq[0]
    for i in seq:
        if i > x:
            x = i
    return x
print(f([1, 2, 4, 5, 7, 9, 10]))

import random

def h(n, min_val, max_val):
    m = 0
    for i in range(n):
        x = random.randint(min_val, max_val)
        m += x
    return m

def func(li, num):
    if num == 1:
        li.append(1)
        return 1
    elif num >= 2:
        li.append(num * func(li, num - 1))
        return li[-1] + li[-2]

mylist = []
result = func(mylist, 4)
print(mylist, result, sep=",")

emails = ["test@example.com", "hello@domain.net", "info@website.org"]

domains = []

for email in emails:
    domains.append(email.split("@")[-1])

print(domains)
s = ""

for i in range(0, 20, 2):
    if i <= 10:
        s = s + str(i * 2 + 1) + "_"

print(s)

class Drink:
    def drink(self):
        return "Drink can be consumed"

class Coffee(Drink):
    def drink(self):
        return "Coffee gives energy"

class Tea(Drink):
    def type(self):
        return "Tea has different types"

def drink_consuming(drink):
    if isinstance(drink, Drink):
        return drink.drink()
    else:
        return "Unknown consuming"

coffee = Coffee()
tea = Tea()

print(drink_consuming(coffee))
print(drink_consuming(tea))
for big in range(101):
    for small in range(101):
        colt = 100 - big - small

        if colt >= 0 and 6 * big + 4 * small + colt == 200:
            print(f"大马：{big}匹，小马：{small}匹，马驹：{colt}匹")

n = int(input())
for i in range(1,n + 1):
    for j in range(1,i + 1):
        ret = i * j
        print(f"{i}*{j}={ret} ",end="\t")
    print()

class Engineer:
    def __init__(self, e_id, name):
        self.e_id = e_id
        self.name = name
        self.Rank = 1

    def print_info(self):
        print(f"engineer:{self.e_id},name:{self.name},Rank:{self.Rank}")

    def up_Rank(self):
        self.Rank += 1
        print(f"engineer:{self.e_id}'s Rank+1,当前Rank:{self.Rank}")

    def down_Rank(self):
        if self.Rank > 1:
            self.Rank -= 1
        print(f"engineer:{self.e_id}'s Rank-1,当前Rank:{self.Rank}")


e1 = Engineer("111", "李四")

e1.print_info()
e1.up_Rank()
e1.down_Rank()
"""