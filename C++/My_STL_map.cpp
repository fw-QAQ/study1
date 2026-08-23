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
 /*这里我们默认按key/value结构实现*/
template<class T>
struct RBTreeNode
{
	T _data;
	RBTreeNode<T>* _left;
	RBTreeNode<T>* _right;
	RBTreeNode<T>* _parent;
	Colour _col;

	RBTreeNode(const T& data)
		: _data(data)
		, _left(nullptr)
		, _right(nullptr)
		, _parent(nullptr)
		, _col(RED)
	{
	}
};

//
//template<class K, class V>
//class RBTree
//{
//	typedef RBTreeNode<K, V> Node;
//public:
//	bool Insert(const pair<K, V>& kv)
//	{
//		if (_root == nullptr)
//		{
//			_root = new Node(kv);
//			_root->_col = BLACK;
//			return true;
//		}
//		Node* sub = new Node(kv);
//		Node* cur = _root;
//		Node* parent = nullptr;
//		while (cur != nullptr)
//		{
//			parent = cur;
//			if (cur->_kv.first > kv.first)
//			{
//				cur = cur->_left;
//			}
//			else if (cur->_kv.first < kv.first)
//			{
//				cur = cur->_right;
//			}
//			else
//			{
//				delete sub;
//				return false;
//			}
//		}
//		if (parent->_kv.first > kv.first)
//		{
//			parent->_left = sub;
//		}
//		else 
//		{
//			parent->_right = sub;
//		}
//		sub->_parent = parent;
//		sub->_col = RED;
//		cur = sub;
//		while (parent && parent->_col != BLACK)
//		{
//			Node* grandparent = parent->_parent;
//			if (grandparent->_left == parent)
//			{
//				Node* uncle = grandparent->_right;
//			}
//			else
//			{
//				Node* uncle = grandparent->_left;
//			}
//			if (uncle && uncle->_col == RED)
//			{
//				parent->_col = BLACK;
//				uncle->_col = BLACK;
//				grandparent->_col = RED;
//				parent = grandparent->_parent;
//				cur = grandparent;
//				continue;
//			}
//			else if (grandparent->_left == parent && parent->_left == cur)
//			{
//				parent->_col = BLACK;
//				grandparent->_col = RED;
//				RotateR(grandparent);
//				break;
//			}
//			else if (grandparent->_right == parent && parent->_right == cur)
//			{
//				parent->_col = BLACK;
//				grandparent->_col = RED;
//				RotateL(grandparent);
//				break;
//			}
//			else if (grandparent->_left == parent && parent->_right == cur)
//			{
//				cur->_col = BLACK;
//				grandparent->_col = RED;
//				RotateLR(grandparent);
//				break;
//			}
//			else
//			{
//				cur->_col = BLACK;
//				grandparent->_col = RED;
//				RotateRL(grandparent);
//				break;
//			}
//		}
//		_root->_col = BLACK;
//		return true;
//	}
//	void _InOrder(Node* root)
//	{
//		if (root == nullptr)
//		{
//			return;
//		}
//
//		_InOrder(root->_left);
//		cout << root->_kv.first << " ";
//		_InOrder(root->_right);
//	}
//
//	// 前序递归遍历
//	bool Check(Node* root, int blackNum, const int refNum)
//	{
//		if (root == nullptr)
//		{
//			// 前序遍历走到空时，意味着一条路径走完了
//			//cout << blackNum << endl;
//			if (refNum != blackNum)
//			{
//				cout << "存在黑色结点的数量不相等的路径" << endl;
//				return false;
//			}
//			return true;
//		}
//
//		// 检查孩子不太方便，因为孩子有两个，且不一定存在，反过来检查父亲就方便多了
//		if (root->_col == RED && root->_parent && root->_parent->_col == RED)
//		{
//			cout << root->_kv.first << "存在连续的红色结点" << endl;
//			return false;
//		}
//
//		if (root->_col == BLACK)
//		{
//			blackNum++;
//		}
//
//		return Check(root->_left, blackNum, refNum)
//			&& Check(root->_right, blackNum, refNum);
//	}
//
//
//	bool IsBalanceTree()
//	{
//		if (_root == nullptr)
//			return true;
//
//
//		if (_root->_col == RED)
//			return false;
//
//
//		// 参考值
//		int refNum = 0;
//		Node* cur = _root;
//		while (cur)
//		{
//			if (cur->_col == BLACK)
//			{
//				++refNum;
//			}
//			cur = cur->_left;
//		}
//
//
//		return Check(_root, 0, refNum);
//	}
//	void RotateR(Node* pParent)
//	{
//		Node* L_child = pParent->_left;
//		pParent->_left = L_child->_right;
//		if (L_child->_right != nullptr)
//		{
//			L_child->_right->_parent = pParent;
//		}
//		L_child->_right = pParent;
//		if (pParent->_parent == nullptr)
//		{
//			L_child->_parent = nullptr;
//			_root = L_child;
//		}
//		else
//		{
//			if (pParent->_parent->_pleft == pParent)
//			{
//				pParent->_parent->_left = L_child;
//			}
//			else
//			{
//				pParent->_parent->_right = L_child;
//			}
//			L_child->_parent = pParent->_parent;
//		}
//		pParent->_parent = L_child;
//
//	}
//	// 左单旋
//	void RotateL(Node* pParent)
//	{
//		Node* subR = pParent->_right;
//		Node* subRL = subR->_left;
//		Node* grandparent = pParent->_parent;
//		pParent->_right = subRL;
//		if (subRL != nullptr)
//		{
//			subRL->_parent = pParent;
//		}
//		pParent->_parent = subR;
//		subR->_left = pParent;
//		if (grandparent == nullptr)
//		{
//			subR->_parent = nullptr;
//			_root = subR;
//		}
//		else
//		{
//			if (grandparent->_left == pParent)
//			{
//				grandparent->_left = subR;
//			}
//			else
//			{
//				grandparent->_right = subR;
//			}
//			subR->_parent = grandparent;
//		}
//		
//	}
//	// 右左双旋
//	void RotateRL(Node* pParent)
//	{
//		Node* subR = pParent->_right;
//		Node* subRL = subR->_left;
//		RotateR(pParent->_right);
//		RotateL(pParent);
//	}
//	// 左右双旋
//	void RotateLR(Node* pParent)
//	{
//		Node* subL = pParent->_left;
//		Node* subLR = subL->_right;
//		RotateL(pParent->_left);
//		RotateR(pParent);
//	}
//
//
//
//private:
//	Node* _root = nullptr;
//};
//int main()
//{
//
//	RBTree<int,int>test;
//	return 0;
//}


template<class T>
struct RBTreeIterator
{
	typedef RBTreeNode<T> Node;
	typedef RBTreeIterator<T> Self;
	Node* _node;

	RBTreeIterator(Node* node)
		:_node(node)
	{

	}

	// 请完善迭代器的++操作，让迭代器可以移动
	Self& operator++()
	{
		if (_node == nullptr)
		{
			return Self(nullptr);
		}
		if (_node->_right != nullptr)
		{
			Node* cur = _node;
			Node* parent = nullptr;
			while (cur != nullptr)
			{
				parent = cur;
				cur = cur->_right;
			}
			_node = parent;
		}
		else if (_node->_right == nullptr)
		{
			Node* cur = _node;
			Node* parent = cur->_parent;
			while (parent)
			{
				if (cur == parent->_left)
				{
					break;
				}
				else
				{
					cur = parent;
					parent = parent->_parent;
				}
			}
			_node = parent;
			return *this;
		}
	}

	// 请完善下面两个操作，让迭代器可以像指针一样操作
	T& operator*()
	{
		return _node->_data;
	}
	T* operator->()
	{
		return &_node->_data;
	}

	// 请完善下面两个操作，让迭代器能够支持比较
	bool operator!=(const Self& s)const
	{
		return _node != s._node;
	}
	bool operator==(const Self& s)const
	{
		return _node == s._node;
	}
};



// 注意：红黑树完整操作参考课堂代码
// 此处给红黑树添加迭代器，其他用不到的操作暂被拿掉，只留下红黑树构建的核心操作
template<class K, class T, class KeyOfT>
class RBTree
{
	typedef RBTreeNode<T> Node;
	typedef RBTreeIterator<T> Iterator;
	typedef const RBTreeIterator<T> const_Iterator;
public:
	// 请给红黑树的迭代器取别名，方便后序使用
	// ________________________

	// 请完善Begin() 和 End()方法
	Iterator Begin()
	{
		Node* cur = _root;
		Node* parent = nullptr;
		while (cur != nullptr)
		{
			parent = cur;
			cur = cur->_left;
		}
		return  Iterator(parent);
	}
	const_Iterator Begin()const
	{
		Node* cur = _root;
		Node* parent = nullptr;
		while (cur != nullptr)
		{
			parent = cur;
			cur = cur->_left;
		}
		return  const_Iterator(parent);
	}
	Iterator End()
	{
		return Iterator(nullptr);
	}
	const_Iterator End()const
	{
		return const_Iterator(nullptr);
	}


	~RBTree()
	{
		Destroy(_root);
		_root = nullptr;
	}


	bool Insert(const T& data)
	{
		if (_root == nullptr)
		{
			_root = new Node(data);
			_root->_col = BLACK;
			return true;
		}


		KeyOfT kot;
		Node* parent = nullptr;
		Node* cur = _root;
		while (cur)
		{
			if (kot(cur->_data) < kot(data))
			{
				parent = cur;
				cur = cur->_right;
			}
			else if (kot(cur->_data) > kot(data))
			{
				parent = cur;
				cur = cur->_left;
			}
			else
			{
				return false;
			}
		}


		cur = new Node(data);
		// 新增节点。颜色红色给红色
		cur->_col = RED;
		if (kot(parent->_data) < kot(data))
		{
			parent->_right = cur;
		}
		else
		{
			parent->_left = cur;
		}
		cur->_parent = parent;

		while (parent && parent->_col == RED)
		{
			Node* grandfather = parent->_parent;
			//    g
			//  p   u
			if (parent == grandfather->_left)
			{
				Node* uncle = grandfather->_right;
				if (uncle && uncle->_col == RED)
				{
					// u存在且为红 -》变色再继续往上处理
					parent->_col = uncle->_col = BLACK;
					grandfather->_col = RED;


					cur = grandfather;
					parent = cur->_parent;
				}
				else
				{
					// u存在且为黑或不存在 -》旋转+变色
					if (cur == parent->_left)
					{
						//    g
						//  p   u
						//c
						//单旋
						RotateR(grandfather);
						parent->_col = BLACK;
						grandfather->_col = RED;
					}
					else
					{
						//    g
						//  p   u
						//    c
						//双旋
						RotateL(parent);
						RotateR(grandfather);


						cur->_col = BLACK;
						grandfather->_col = RED;
					}
					break;
				}
			}
			else
			{
				//    g
				//  u   p
				Node* uncle = grandfather->_left;
				// 叔叔存在且为红，-》变色即可
				if (uncle && uncle->_col == RED)
				{
					parent->_col = uncle->_col = BLACK;
					grandfather->_col = RED;

					// 继续往上处理
					cur = grandfather;
					parent = cur->_parent;
				}
				else // 叔叔不存在，或者存在且为黑
				{
					// 情况二：叔叔不存在或者存在且为黑
					// 旋转+变色
					//      g
					//   u     p
					//            c
					if (cur == parent->_right)
					{
						RotateL(grandfather);
						parent->_col = BLACK;
						grandfather->_col = RED;
					}
					else
					{
						//		g
						//   u     p
						//      c
						RotateR(parent);
						RotateL(grandfather);
						cur->_col = BLACK;
						grandfather->_col = RED;
					}
					break;
				}
			}
		}

		_root->_col = BLACK;
		return true;
	}
private:
	void RotateL(Node* parent)
	{
		Node* subR = parent->_right;
		Node* subRL = subR->_left;

		parent->_right = subRL;
		if (subRL)
			subRL->_parent = parent;

		Node* parentParent = parent->_parent;

		subR->_left = parent;
		parent->_parent = subR;


		if (parentParent == nullptr)
		{
			_root = subR;
			subR->_parent = nullptr;
		}
		else
		{
			if (parent == parentParent->_left)
			{
				parentParent->_left = subR;
			}
			else
			{
				parentParent->_right = subR;
			}

			subR->_parent = parentParent;
		}
	}


	void  RotateR(Node* parent)
	{
		Node* subL = parent->_left;
		Node* subLR = subL->_right;

		parent->_left = subLR;
		if (subLR)
			subLR->_parent = parent;

		Node* parentParent = parent->_parent;

		subL->_right = parent;
		parent->_parent = subL;

		if (parentParent == nullptr)
		{
			_root = subL;
			subL->_parent = nullptr;
		}
		else
		{
			if (parent == parentParent->_left)
			{
				parentParent->_left = subL;
			}
			else
			{
				parentParent->_right = subL;
			}
			subL->_parent = parentParent;
		}
	}

	void Destroy(Node* root)
	{
		if (root == nullptr)
			return;

		Destroy(root->_left);
		Destroy(root->_right);
		delete root;
	}

private:
	Node* _root = nullptr;
};