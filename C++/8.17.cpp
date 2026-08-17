#include<iostream>
#include<cassert>
using namespace std;
template<class T>
struct AVLTreeNode
{
	AVLTreeNode(const T& data = T())
		: _pLeft(nullptr)
		, _pRight(nullptr)
		, _pParent(nullptr)
		, _data(data)
		, _bf(0)
	{

	}

	AVLTreeNode<T>* _pLeft;
	AVLTreeNode<T>* _pRight;
	AVLTreeNode<T>* _pParent;
	T _data;
	int _bf;   // 节点的平衡因子
};


// AVL: 二叉搜索树 + 平衡因子的限制
template<class T>
class AVLTree
{
	typedef AVLTreeNode<T> Node;
public:
	AVLTree()
		: _pRoot(nullptr)
	{
	}

	// 在AVL树中插入值为data的节点
	bool Insert(const T& data)
	{
		if (_pRoot == nullptr)
		{
			if (_pRoot = new Node(data))
			{
				return true;
			}
			else
			{
				return false;
			}
		}
		Node* newnode = new  Node(data);
		Node* cur = _pRoot;
		Node* parent = cur;
		while (cur != nullptr)
		{
			parent = cur;
			if (cur->_data > data)
			{
				cur = cur->_pLeft;
			}
			else if(cur->_data < data)
			{
				cur = cur->_pRight;
			}
			else
			{
				return false;
			}
		}
		cur = newnode;
		newnode->_pParent = parent;
		if (newnode->_data > parent->_data)
		{
			parent->_pRight = newnode;
		}
		else
		{
			parent->_pLeft = newnode;
		}
		while (parent != nullptr)
		{
			if (parent->_pLeft == cur)
			{
				parent->_bf--;
			}
			else
			{
				parent->_bf++;
			}

			if (parent->_bf == 0)
			{
				break;
			}
			else if (parent->_bf > 2)
			{
				assert(false);
			}
			if (parent->_bf == -2)
			{
				if (cur->_bf == -1)
				{
					RotateR(parent);
				}
				else if (cur->_bf == 1)
				{
					RotateLR(parent);
				}
				else
				{
					assert(false);
				}
				break;
			}
			else if (parent->_bf == 2)
			{
				if (cur->_bf == 1)
				{
					RotateL(parent);
				}
				else if (cur->_bf == -1)
				{
					RotateRL(parent);
				}
				else
				{
					assert(false);
				}
				break;
			}
			else
			{
				assert(false);
			}
			

			parent = parent->_pParent;
			cur = parent;
		}
			
		return true;
	}

	// AVL树的验证
	bool IsAVLTree()
	{
		return _IsAVLTree(_pRoot);
	}
private:
	// 根据AVL树的概念验证pRoot是否为有效的AVL树
	bool _IsAVLTree(Node* pRoot)
	{
		if (abs(_Height(pRoot)) > 2)
		{
			return false;
		}
		else
		{
			return true;
		}
	}
	size_t _Height(Node* pRoot)
	{
		if (pRoot == nullptr)
		{
			return 0;
		}
		return max(_Height(pRoot->_pLeft), _Height(pRoot->_pRight)) + 1;
	}
	// 右单旋
	void RotateR(Node* pParent)
	{
		Node* L_child = pParent->_pLeft;
		pParent->_pLeft = L_child->_pRight;
		if (L_child->_pRight != nullptr)
		{
			L_child->_pRight->_pParent = pParent;
		}
		L_child->_pRight = pParent;
		if (pParent->_pParent == nullptr)
		{
			L_child->_pParent = nullptr;
			_pRoot = L_child;
		}
		else
		{
			if (pParent->_pParent->_pLeft == pParent)
			{
				pParent->_pParent->_pLeft = L_child;
			}
			else
			{
				pParent->_pParent->_pRight = L_child;
			}
			L_child->_pParent = pParent->_pParent;
		}
		pParent->_pParent = L_child;
		L_child->_bf = 0;
		pParent->_bf = 0;
	}
	// 左单旋
	void RotateL(Node* pParent)
	{
		Node* subR = pParent->_pRight;
		Node* subRL = subR->_pLeft;
		Node* grandparent = pParent->_pParent;
		pParent->_pRight = subRL;
		if (subRL != nullptr)
		{
			subRL->_pParent = pParent;
		}
		pParent->_pParent = subR;
		if (grandparent == nullptr)
		{
			subR->_pParent = nullptr;
			_pRoot = subR;
		}
		else
		{
			if (grandparent->_pLeft == pParent)
			{
				grandparent->_pLeft = subR;
			}
			else
			{
				grandparent->_pRight = subR;
			}
			subR->_pParent = grandparent;
		}
		subR->_bf = 0;
		pParent->_bf = 0;
	}
	// 右左双旋
	void RotateRL(Node* pParent)
	{
		Node* subR = pParent->_pRight;
		Node* subRL = subR->_pLeft;
		int bf = subRL->_bf;
		RotateR(pParent->_pRight);
		RotateL(pParent);
		if (bf == 0)
		{
			pParent->_bf = 0;
			subR->_bf = 0;
		}
		else if (bf == 1)
		{
			pParent->_bf = -1;
			subR->_bf = 0;
		}
		else if (bf == -1)
		{
			pParent->_bf = 0;
			subR->_bf = 1;
		}
		else
		{
			assert(false);
		}
		subRL->_bf = 0;
	}
	// 左右双旋
	void RotateLR(Node* pParent)
	{
		Node* subL = pParent->_pLeft;
		Node* subLR = subL->_pRight;
		int bf = subLR->_bf;
		RotateL(pParent->_pLeft);
		RotateR(pParent);
		if (bf == 0)
		{
			subL->_bf = 0;
			pParent->_bf = 0;
		}
		else if (bf == -1)
		{
			subL->_bf = 0;
			pParent->_bf = 1;
		}
		else if (bf == 1)
		{
			subL->_bf = -1;
			pParent->_bf = 0;
		}
		else
		{
			assert(false);
		}

		subLR->_bf = 0;
	}

private:
	Node* _pRoot;
};