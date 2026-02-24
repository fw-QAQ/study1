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