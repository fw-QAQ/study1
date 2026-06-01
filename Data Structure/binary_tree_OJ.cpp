#include<iostream>
using namespace std;
  struct TreeNode {
     int val;
     TreeNode *left;
     TreeNode *right;
     TreeNode() : val(0), left(nullptr), right(nullptr) {}
     TreeNode(int x) : val(x), left(nullptr), right(nullptr) {}
     TreeNode(int x, TreeNode *left, TreeNode *right) : val(x), left(left), right(right) {}
  };
 
  class Solution {
  public:
      bool isBalanced(TreeNode* root) {
          if (root == NULL)
          {
              return true;
          }
          if (abs(maxheight(root->left) - maxheight(root->right)) > 1)
          {
              return false;
          }

          return isBalanced(root->left) && isBalanced(root->right);
      }
      int maxheight(TreeNode* root)
      {
          if (root == NULL)
          {
              return 0;
          }
          return max(maxheight(root->left), maxheight(root->right)) + 1;
      }


       TreeNode* invertTree(TreeNode* root) {

              if (root == NULL)

              {

                  return NULL;

              }

              TreeNode* left = invertTree(root->left);

              TreeNode* right = invertTree(root->right);

              root->left = right;

              root->right = left;

              return root;

          }
  };