#include<string>
#include<iostream>
#include<cassert>
#ifdef _WIN32
#include<windows.h>
#endif
using namespace std;

void InitConsoleEncoding()
{
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);
#endif
}

template<class K, class V>

class BSTree
{
	struct BSTreeNode
	{
		K _key;
		V _value;
		BSTreeNode* _left;
		BSTreeNode* _right;

		explicit BSTreeNode(const K& key,const V& value)
			: _key(key)
			,_value(value)
			, _left(nullptr)
			, _right(nullptr)
		{

		}

	};
typedef BSTreeNode Node;
public:
	BSTree()
		:_root(nullptr)
	{

	}
	~BSTree()
	{
		Destroy(_root);
	}
	void Destroy(Node* root)
	{
		if (root == nullptr)
		{
			return;
		}
		Destroy(root->_left);
		Destroy(root->_right);
		delete root;
		root = nullptr;
	}
	bool Insert(const K& key, const V& value)
	{
		Node* new_node = new Node(key,value);
		if (_root == nullptr)
		{
			_root = new_node;
			return true;
		}
		Node* parent = _root;
		Node* cur = _root;
		while (cur != nullptr)
		{
			if (new_node->_key > cur->_key)
			{
				parent = cur;
				cur = cur->_right;
			}
			else if(new_node->_key < cur->_key)
			{
				parent = cur;
				cur = cur->_left;
			}
			else
			{
				return false;
			}
		}
		if (new_node->_key < parent->_key)
		{
			parent->_left = new_node;
		}
		else
		{
			parent->_right = new_node;
		}
		return true;
	}
	Node* Find(const K& key)
	{
		Node* cur = _root;
		while (cur)
		{
			if (cur->_key == key)
			{
				return cur;
			}
			else if (cur->_key > key)
			{
				cur = cur->_left;
			}
			else
			{
				cur = cur->_right;
			}
		}
		return nullptr;
	}
	bool Erase(const K& key)
	{
		Node* parent = nullptr;
		Node* cur = _root;


		while (cur)
		{
			if (cur->_key > key)
			{
				parent = cur;
				cur = cur->_left;
			}
			else if (cur->_key < key)
			{
				parent = cur;
				cur = cur->_right;
			}
			else
			{
				break;
			}
		}
		if (cur == _root)
		{
			_root = nullptr;
		}
		if (cur == nullptr)
		{
			return false;
		}
		if (cur->_left == nullptr)
		{
			if (parent->_left == cur)
			{
				parent->_left = cur->_right;
			}
			else
			{
				parent->_right = cur->_right;
			}
			
		}
		else if (cur->_right == nullptr)
		{
			if (parent->_left == cur)
			{
				parent->_left = cur->_left;
			}
			else
			{
				parent->_right = cur->_left;
			}
			
		}
		else
		{
			Node* minParent = cur;
			Node* minNode = cur->_right;
			while (minNode->_left)
			{
				minParent = minNode;
				minNode = minNode->_left;
			}
			swap(cur->_key, minNode->_key);
			swap(cur->_value, minNode->_value);
			parent = minParent;
			cur = minNode;
		}
		delete cur;
		cur = nullptr;
		return true;
	}
	void _InOrder(Node* root)
	{
		
		if (root == nullptr)
		{
			return;
		}
		_InOrder(root->_left);
		cout << root->_key << root->_value;
		_InOrder(root->_right);
	}
	void InOrder()
	{
		_InOrder(_root);
	}
private:
	Node* _root = nullptr;
};

void TestBSTree()
{
	/*BSTree<string, string> dict;
	dict.Insert("insert", "插入");
	dict.Insert("erase", "删除");
	dict.Insert("left", "左边");
	dict.Insert("string", "字符串");

	string str;
	while (cin >> str)
	{
		auto ret = dict.Find(str);
		if (ret)
		{
			cout << str << ":" << ret->_value << endl;
		}
		else
		{
			cout << "单词拼写错误" << endl;
		}
	}*/

	string strs[] = { "苹果", "西瓜", "苹果", "樱桃", "苹果", "樱桃", "苹果", "樱桃", "苹果" };
	// 统计水果出现的次
	BSTree<string, int> countTree;
	for (auto str : strs)
	{
		auto ret = countTree.Find(str);
		if (ret == NULL)
		{
			countTree.Insert(str, 1);
		}
		else
		{
			ret->_value++;
		}
	}
	countTree.InOrder();
}
int main()
{
	InitConsoleEncoding();
	TestBSTree();
	return 0;
}
