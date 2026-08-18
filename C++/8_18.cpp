#include<iostream>
#include<cassert>
using namespace std;
#pragma once
// 枚举值表示颜色
enum Colour
{
	RED,
	BLACK
};
// 这里我们默认按key/value结构实现
template<class K, class V>
struct RBTreeNode
{
	// 这里更新控制平衡也要加入parent指针
	pair<K, V> _kv;
	RBTreeNode<K, V>* _left;
	RBTreeNode<K, V>* _right;
	RBTreeNode<K, V>* _parent;
	Colour _col;
	RBTreeNode(const pair<K, V>& kv)
		:_kv(kv)
		, _left(nullptr)
		, _right(nullptr)
		, _parent(nullptr)
		,_col(RED)
	{

	}
};


template<class K, class V>
class RBTree
{
	typedef RBTreeNode<K, V> Node;
public:
	bool Insert(const pair<K, V>& kv)
	{
		if (_root == nullptr)
		{
			_root = new Node(kv);
			_root->_col = BLACK;
			return true;
		}
		Node* sub = new Node(kv);
		Node* cur = _root;
		Node* parent = nullptr;
		while (cur != nullptr)
		{
			parent = cur;
			if (cur->_kv.first > kv.first)
			{
				cur = cur->_left;
			}
			else if (cur->_kv.first < kv.first)
			{
				cur = cur->_right;
			}
			else
			{
				delete sub;
				return false;
			}
		}
		if (parent->_kv.first > kv.first)
		{
			parent->_left = sub;
		}
		else 
		{
			parent->_right = sub;
		}
		sub->_parent = parent;
		sub->_col = RED;
		cur = sub;
		while (parent && parent->_col != BLACK)
		{
			Node* grandparent = parent->_parent;
			if (grandparent->_left == parent)
			{
				Node* uncle = grandparent->_right;
			}
			else
			{
				Node* uncle = grandparent->_left;
			}
			if (uncle && uncle->_col == RED)
			{
				parent->_col = BLACK;
				uncle->_col = BLACK;
				grandparent->_col = RED;
				parent = grandparent->_parent;
				cur = grandparent;
				continue;
			}
			else if (grandparent->_left == parent && parent->_left == cur)
			{
				parent->_col = BLACK;
				grandparent->_col = RED;
				RotateR(grandparent);
				break;
			}
			else if (grandparent->_right == parent && parent->_right == cur)
			{
				parent->_col = BLACK;
				grandparent->_col = RED;
				RotateL(grandparent);
				break;
			}
			else if (grandparent->_left == parent && parent->_right == cur)
			{
				cur->_col = BLACK;
				grandparent->_col = RED;
				RotateLR(grandparent);
				break;
			}
			else
			{
				cur->_col = BLACK;
				grandparent->_col = RED;
				RotateRL(grandparent);
				break;
			}
		}
		_root->_col = BLACK;
		return true;
	}
	void _InOrder(Node* root)
	{
		if (root == nullptr)
		{
			return;
		}

		_InOrder(root->_left);
		cout << root->_kv.first << " ";
		_InOrder(root->_right);
	}

	// 前序递归遍历
	bool Check(Node* root, int blackNum, const int refNum)
	{
		if (root == nullptr)
		{
			// 前序遍历走到空时，意味着一条路径走完了
			//cout << blackNum << endl;
			if (refNum != blackNum)
			{
				cout << "存在黑色结点的数量不相等的路径" << endl;
				return false;
			}
			return true;
		}

		// 检查孩子不太方便，因为孩子有两个，且不一定存在，反过来检查父亲就方便多了
		if (root->_col == RED && root->_parent && root->_parent->_col == RED)
		{
			cout << root->_kv.first << "存在连续的红色结点" << endl;
			return false;
		}

		if (root->_col == BLACK)
		{
			blackNum++;
		}

		return Check(root->_left, blackNum, refNum)
			&& Check(root->_right, blackNum, refNum);
	}


	bool IsBalanceTree()
	{
		if (_root == nullptr)
			return true;


		if (_root->_col == RED)
			return false;


		// 参考值
		int refNum = 0;
		Node* cur = _root;
		while (cur)
		{
			if (cur->_col == BLACK)
			{
				++refNum;
			}
			cur = cur->_left;
		}


		return Check(_root, 0, refNum);
	}
	void RotateR(Node* pParent)
	{
		Node* L_child = pParent->_left;
		pParent->_left = L_child->_right;
		if (L_child->_right != nullptr)
		{
			L_child->_right->_parent = pParent;
		}
		L_child->_right = pParent;
		if (pParent->_parent == nullptr)
		{
			L_child->_parent = nullptr;
			_root = L_child;
		}
		else
		{
			if (pParent->_parent->_pleft == pParent)
			{
				pParent->_parent->_left = L_child;
			}
			else
			{
				pParent->_parent->_right = L_child;
			}
			L_child->_parent = pParent->_parent;
		}
		pParent->_parent = L_child;

	}
	// 左单旋
	void RotateL(Node* pParent)
	{
		Node* subR = pParent->_right;
		Node* subRL = subR->_left;
		Node* grandparent = pParent->_parent;
		pParent->_right = subRL;
		if (subRL != nullptr)
		{
			subRL->_parent = pParent;
		}
		pParent->_parent = subR;
		subR->_left = pParent;
		if (grandparent == nullptr)
		{
			subR->_parent = nullptr;
			_root = subR;
		}
		else
		{
			if (grandparent->_left == pParent)
			{
				grandparent->_left = subR;
			}
			else
			{
				grandparent->_right = subR;
			}
			subR->_parent = grandparent;
		}
		
	}
	// 右左双旋
	void RotateRL(Node* pParent)
	{
		Node* subR = pParent->_right;
		Node* subRL = subR->_left;
		RotateR(pParent->_right);
		RotateL(pParent);
	}
	// 左右双旋
	void RotateLR(Node* pParent)
	{
		Node* subL = pParent->_left;
		Node* subLR = subL->_right;
		RotateL(pParent->_left);
		RotateR(pParent);
	}



private:
	Node* _root = nullptr;
};
int main()
{

	RBTree<int,int>test;
	return 0;
}