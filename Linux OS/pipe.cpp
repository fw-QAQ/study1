 #include <iostream>
 #include <string>
 #include <cstdio>
 #include <unistd.h>
 #include <sys/types.h>
 #include <sys/wait.h>

 int main()
 {
     int fd[2];

     int ret = pipe(fd);
     if(ret < 0)
     {
         perror("pipe");
         return -1;
     }
     pid_t pid = fork(); 

     if (pid < 0)
     {
         perror("fork");
         close(fd[0]);
         close(fd[1]);
         return 1;
     }
     else if (pid == 0)
     {
        close(fd[1]);


         char buffer[100] = {};

         // TODO 4：调用 read()
         ssize_t n = read(fd[0],buffer,sizeof(buffer)); // 替换为正确的调用

         if (n > 0)
         {
             buffer[n] = '\0';
             std::cout << buffer << std::endl;

         }
         else if (n < 0)
         {
             perror("read");
         }

         close(fd[0]);
         return n < 0 ? 1 : 0;
     }
     else
     {
         close(fd[0]);
         std::string msg = "i am father";
         write(fd[1],msg.c_str(),msg.size());
         close(fd[1]);
         wait(NULL);
     }

     return 0;
 }
//#include <vector>
//#include<iostream>
//using namespace std;
//class Solution {
//public:
//    int minOperations(vector<int>& nums, int x) {
//        int sum = 0;
//        for (auto a : nums)
//        {
//            sum += a;
//        }
//        x = sum - x;
//        int left = 0, right = 0, ret = -1;
//        int n = nums.size();
//        while (right< n)
//        {
//            x -= nums[right];
//            if (x > 0)
//            {
//                right++;
//            }
//            else if (x < 0)
//            {
//                x += nums[left];
//                if (x == 0)
//                {
//                    ret = max(ret, right - left + 1);
//                }
//                left++;
//            }
//            else
//            {
//                ret = max(ret, right - left + 1);
//                x += nums[left++];
//            }
//            right++;
//        }
//        if (ret == -1) return ret;
//        else return nums.size() - ret;
//    }
//};
//vector<int>test = { 3,2,20,1,1,3 };
//int main()
//{
//    Solution sl;
//    int n = sl.minOperations(test, 10);
//}