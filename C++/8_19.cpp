class Solution {
public:
    vector<int> twoSum(vector<int>& price, int target) {
        int left = 0;
        int right = price.size() - 1;
        vector<int>ret;
        while (left < right)
        {
            int tmp = price[left] + price[right];
            if (tmp == target)
            {
                ret.push_back(price[left]);
                ret.push_back(price[right]);
                return ret;
            }
            else if (tmp > target)
            {
                right--;
            }
            else {
                left++;
            }
        }
        return ret;
    }
};