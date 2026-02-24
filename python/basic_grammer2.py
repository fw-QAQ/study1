import torch 
motorcycles = ['honda','yamaha','suzuki']
print(motorcycles)
motorcycles.append('ducati')
print(motorcycles)
motorcycles.insert(0,'ducati')
print(motorcycles)
del motorcycles[0]
print(motorcycles)
popped_motorcycle =motorcycles.pop(0)
print(motorcycles)
motorcycles.remove('ducati')
print(motorcycles)
cars = ['bmw','audi','toyota','subaru']
cars.sort()
print(cars)
cars = ['bmw','audi','toyota','subaru']
cars.sort(reverse=True)
print(cars)
print('\n')
cars = ['bmw','audi','toyota','subaru']
print(cars)
print(sorted(cars))
print(sorted(cars,reverse=True))
print(cars)
print('\n')
cars = ['bmw','audi','toyota','subaru']
print(cars)
cars.reverse()
print(cars)
print('\n')
cars = ['bmw','audi','toyota','subaru','car']
print(len(cars))