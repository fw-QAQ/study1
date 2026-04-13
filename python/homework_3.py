
def CountChar(string):
    counts = [0] * 26
    for ch in string:
        if ch.isalpha():
            index = ord(ch.lower()) - ord('a')
            counts[index] += 1
            
    return counts

def TwoNumsSum(number_string, target):
    nums = list(map(int, number_string.split(',')))
    
    l = 0
    r = len(nums) - 1

    while l < r:
        s = nums[l] + nums[r]
        if s == target:
            return [l + 1, r + 1]   # 题目要求下标从1开始
        elif s < target:
            l += 1
        else:
            r -= 1


print(TwoNumsSum(input(), int(input())))
def PrintYanghui(n):
    row = []
    for i in range(n):
        new_row = [1] * (i + 1)   # 先把这一行全设成1
        
        for j in range(1, i):
            new_row[j] = row[j - 1] + row[j]
        
        print(' '.join(map(str, new_row)))
        row = new_row

PrintYanghui(int(input()))
def find_person(dict_users, strU):
    if strU in dict_users:
        return dict_users[strU]
    else:
        return 'Not Found'


if __name__ == "__main__":
    dict_users = {
        'xiaoyun': '88888',
        'xiaohong': '5555555',
        'xiaoteng': '11111',
        'xiaoyi': '12341234',
        'xiaoyang': '1212121'
    }

    strU = input()
    print(find_person(dict_users, strU))
def CountFeq(s):
    # 去掉标点
    s = s.replace(',', ' ')
    s = s.replace('.', ' ')
    
    # 按空格切分单词
    words = s.split()
    
    # 用字典统计词频
    a_dict = {}
    for word in words:
        a_dict[word] = a_dict.get(word, 0) + 1
    
    return a_dict


if __name__ == "__main__":
    s = "Not clumsy person in this world, only lazy people, only people can not hold out until the last."
    
    s_dict = CountFeq(s.lower())
    word = input().lower()
    
    print(s_dict.get(word, 0))
flight = ["a,b", "c2,d", "b,em", "em,c2", "f,d", "fn,c2"]

# 先把航班表处理成字典
flight_dict = {}
for item in flight:
    s, t = item.split(',')
    flight_dict[s] = t


def MaxFlights(start):
    num = 0
    cur = start

    while cur in flight_dict:
        cur = flight_dict[cur]
        num += 1

    return num


print(MaxFlights(input()))
scores = {
    'M1034': {'0001': 88, '0002': 85, '1002': 90, '2000': 92},
    'M2021': {'0001': 66},
    'M3014': {'0002': 85, '2000': 90, '0001': 85},
    'M1001': {'0001': 92, '3001': 95, '1002': 95, '0002': 88},
    'M3066': {}
}

course = {'0001': 5, '0002': 2, '1002': 4, '2000': 1, '3001': 2}


def ComputeGPA(sid):
    if sid not in scores:
        return -1.00

    student_scores = scores[sid]

    if len(student_scores) == 0:
        return 0.00

    total_score = 0
    total_credit = 0

    for cid, score in student_scores.items():
        credit = course[cid]
        total_score += score * credit
        total_credit += credit

    gpa = total_score / (20 * total_credit)
    return round(gpa, 2)


print(f"{ComputeGPA(input()):.2f}")