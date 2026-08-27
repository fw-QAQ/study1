#include<iostream>
#include<cassert>
#include <Windows.h>
#include<vector>
using namespace std;
//namespace hash_bucket
//{
//	template<class T>
//	struct HashNode
//	{
//		T _data;
//		HashNode<T>* _next;
//		HashNode(const T& data)
//			:_data(data)
//			, _next(nullptr)
//		{
//
//		}
//	};
//
//
//	// K 为 T 中key的类型
//	// T 可能是键值对，也可能是K
//	// KeyOfT: 从T中提取key
//	// Hash将key转化为整形，因为哈希函数使用除留余数法
//	template<class K, class T, class KeyOfT, class Hash>
//	class HashTable
//	{
//		typedef HashNode<T> Node;
//	public:
//		HashTable()
//		{
//			_tables.resize(10, nullptr);
//		}
//
//		// 哈希桶的销毁
//		~HashTable()
//		{
//			for (auto cur : _tables)
//			{
//				while (cur)
//				{
//					Node* next = cur->_next;
//
//					delete cur;
//
//					cur = next;
//				}
//			}
//		}
//
//		// 插入值为data的元素，如果data存在则不插入
//		bool Insert(const T& data)
//		{
//			KeyOfT kot;
//			K key = kot(data);
//			if (_n == _tables.size())
//			{
//				vector<Node*> newTables;
//
//				newTables.resize(
//					_tables.size() * 2,
//					nullptr);
//
//				for (size_t i = 0;
//					i < _tables.size();
//					++i)
//				{
//					Node* cur = _tables[i];
//					while (cur)
//					{
//						Node* next = cur->_next;
//						size_t hashi =hash(kot(cur->_data))% newTables.size();
//						cur->_next =newTables[hashi];
//						newTables[hashi] = cur;
//						cur = next;
//					}
//				}
//				_tables.swap(newTables);
//			}
//			if (Find(key))
//			{
//				return false;
//			}
//			else
//			{
//				size_t location = hash(key) % _tables.size();
//				Node* cur = _tables[location];
//				if (cur == nullptr)
//				{
//					cur->_data = data;
//				}
//				while (cur->_next != nullptr)
//				{
//					cur = cur->_next;
//				}
//				Node* new_node = new Node(data);
//				cur->_next = new_node;
//			}
//			_n++;
//			return true;
//		}
//
//		// 在哈希桶中查找值为key的元素，存在返回true否则返回false﻿
//		bool Find(const K& key)
//		{
//			Hash hash;
//			KeyOfT kot;
//			size_t location = hash(key) % _tables.size();
//			if (location >= _tables.size())
//			{
//				return false;
//			}
//			Node* tmp = _tables[location];
//			while (tmp != nullptr)
//			{
//				if (kot(tmp->_data) == key)
//				{
//					return true;
//				}
//				else
//				{
//					tmp = tmp->_next;
//				}
//			}
//			return false;
//		}
//
//		// 哈希桶中删除key的元素，删除成功返回true，否则返回false
//		bool Erase(const K& key)
//		{
//			Hash hash;
//			KeyOfT kot;
//			if (Find(key))
//			{
//				size_t hashi = hash(key) % _tables.size();
//				Node* cur = _tables[hashi];
//				if (kot(cur->_data) == key)
//				{
//					_tables[hashi] = cur->_next;
//					delete cur;
//				}
//				Node* pre = cur;
//				cur = cur->_next;
//				while (kot(cur->_data) != key)
//				{
//					pre = cur;
//					cur = cur->_next;
//				}
//				pre->_next = cur->_next;
//				delete cur;
//				return true;
//			}
//			else
//			{
//				return false;
//			}
//
//		}
//
//	private:
//		vector<Node*> _tables;  // 指针数组
//		size_t _n = 0;			// 表中存储数据个数
//	};
//}
namespace bit
{
	// 为了实现简单，在哈希桶的迭代器类中需要用到hashBucket本身，
	template<class T>
	struct HashNode
	{
		T _data;
		HashNode<T>* _next;
		HashNode(const T& data)
			:_data(data)
			, _next(nullptr)
		{

		}
	};
	template<class K, class T, class KeyOfT, class Hash>
	struct HBIterator;

	template<class K, class T, class KeyOfT, class Hash>
	class HashTable
	{
		typedef HashNode<T> Node;

		friend struct HBIterator<K, T, KeyOfT, Hash>;
	public:
		typedef HBIterator<K, T, KeyOfT, Hash> Iterator;
		HashTable()
		{
			_tables.resize(10, nullptr);
		}

		// 哈希桶的销毁
		~HashTable()
		{
			for (auto cur : _tables)
			{
				while (cur)
				{
					Node* next = cur->_next;

					delete cur;

					cur = next;
				}
			}
		}
		Iterator begin()
		{
			for (size_t i = 0; i < _tables.size(); ++i)
			{
				if (_tables[i])
				{
					return Iterator(_tables[i], this);
				}
			}

			return end();
		}
		Iterator end()
		{
			return Iterator(nullptr, this);
		}
		size_t size()const
		{
			return _n;
		}
		bool empty()const
		{
			return _n == 0;
		}
		size_t Count(const K& key)
		{
			return Find(key) == end() ? 0 : 1;
		}
		size_t BucketCount() const
		{
			return _tables.size();
		}
		// 插入值为data的元素，如果data存在则不插入
		size_t BucketSize(const K& key) const
		{
			Hash hash;

			size_t hashi =
				hash(key) % _tables.size();

			Node* cur = _tables[hashi];

			size_t count = 0;

			while (cur)
			{
				++count;
				cur = cur->_next;
			}

			return count;
		}
		std::pair<Iterator, bool> Insert(const T& data)
		{
			Hash hash;
			KeyOfT kot;

			const K& key = kot(data);

			// 先判断是否存在
			Iterator pos = Find(key);

			if (pos != end())
			{
				return std::make_pair(pos, false);
			}

			// 负载因子到 1，扩容
			if (_n == _tables.size())
			{
				std::vector<Node*> newTables;

				newTables.resize(
					_tables.size() * 2,
					nullptr);

				for (size_t i = 0;
					i < _tables.size();
					++i)
				{
					Node* cur = _tables[i];

					while (cur)
					{
						Node* next = cur->_next;

						size_t hashi =
							hash(kot(cur->_data))
							% newTables.size();

						// 头插到新桶
						cur->_next = newTables[hashi];
						newTables[hashi] = cur;

						cur = next;
					}
				}

				_tables.swap(newTables);
			}

			size_t hashi =
				hash(key) % _tables.size();

			Node* newNode = new Node(data);

			// 头插
			newNode->_next = _tables[hashi];
			_tables[hashi] = newNode;

			++_n;

			return std::make_pair(
				Iterator(newNode, this),
				true);
		}

		// 在哈希桶中查找值为key的元素，存在返回true否则返回false﻿
		Iterator Find(const K& key)
		{
			Hash hash;
			KeyOfT kot;

			size_t hashi =
				hash(key) % _tables.size();

			Node* cur = _tables[hashi];

			while (cur)
			{
				if (kot(cur->_data) == key)
				{
					return Iterator(cur, this);
				}

				cur = cur->_next;
			}

			return end();
		}

		// 哈希桶中删除key的元素，删除成功返回true，否则返回false
		bool Erase(const K& key)
		{
			Hash hash;
			KeyOfT kot;

			size_t hashi =
				hash(key) % _tables.size();

			Node* prev = nullptr;
			Node* cur = _tables[hashi];

			while (cur)
			{
				if (kot(cur->_data) == key)
				{
					if (prev == nullptr)
					{
						// 删除头节点
						_tables[hashi] = cur->_next;
					}
					else
					{
						prev->_next = cur->_next;
					}

					delete cur;

					--_n;

					return true;
				}

				prev = cur;
				cur = cur->_next;
			}
			return false;
		}

	private:
		vector<Node*> _tables;  // 指针数组
		size_t _n = 0;			// 表中存储数据个数
	};
	// 注意：因为哈希桶在底层是单链表结构，所以哈希桶的迭代器不需要--操作
	template<class K, class T, class KeyOfT, class Hash>
	struct HBIterator
	{
		typedef HashTable<K, T, KeyOfT, Hash> HashTableType;
		typedef HashNode<T>* PNode;
		typedef HBIterator<K, T, KeyOfT, Hash> Self;

		HBIterator(PNode pNode = nullptr,
			HashTableType* pHt = nullptr)
			: _pNode(pNode)
			, _pHt(pHt)
		{
		}

		Self& operator++()
		{
			assert(_pNode);

			// 当前链表还有下一个节点
			if (_pNode->_next)
			{
				_pNode = _pNode->_next;
			}
			else
			{
				Hash hash;
				KeyOfT kot;

				size_t bucketNo =
					hash(kot(_pNode->_data))
					% _pHt->_tables.size();

				++bucketNo;

				while (bucketNo < _pHt->_tables.size())
				{
					if (_pHt->_tables[bucketNo])
					{
						_pNode =
							_pHt->_tables[bucketNo];

						return *this;
					}

					++bucketNo;
				}

				_pNode = nullptr;
			}

			return *this;
		}

		Self operator++(int)
		{
			Self tmp(*this);
			++(*this);
			return tmp;
		}

		T& operator*()
		{
			return _pNode->_data;
		}

		T* operator->()
		{
			return &_pNode->_data;
		}

		bool operator==(const Self& it) const
		{
			return _pNode == it._pNode;
		}

		bool operator!=(const Self& it) const
		{
			return !(*this == it);
		}
		PNode _pNode;
		HashTableType* _pHt;
	};

	// unordered_map中存储的是pair<K, V>的键值对，K为key的类型，V为value的类型，HF哈希函数类型
	// unordered_map在实现时，只需将hashbucket中的接口重新封装即可
	template<class K>
	struct DefHashF
	{
		size_t operator()(const K& key)
		{
			return (size_t)key;
		}
	};

	template<>
	struct DefHashF<std::string>
	{
		size_t operator()(
			const std::string& str)
		{
			size_t hash = 0;

			for (auto ch : str)
			{
				hash *= 131;
				hash += ch;
			}

			return hash;
		}
	};
	template<class K, class V,
		class HF = DefHashF<K>>
		class unordered_map
	{
		// 必须先定义
		struct KeyOfValue
		{
			const K& operator()(
				const std::pair<K, V>& data) const
			{
				return data.first;
			}
		};

		// 再使用 KeyOfValue
		typedef HashTable<
			K,
			std::pair<K, V>,
			KeyOfValue,
			HF
		> HT;

	public:

		using iterator =
			typename HT::Iterator;

		unordered_map()
			: _ht()
		{
		}

		// iterator
		iterator begin()
		{
			return _ht.begin();
		}

		iterator end()
		{
			return _ht.end();
		}

		// capacity
		size_t size() const
		{
			return _ht.size();
		}

		bool empty() const
		{
			return _ht.empty();
		}

		// access
		V& operator[](const K& key)
		{
			std::pair<iterator, bool> ret =
				_ht.Insert(
					std::pair<K, V>(
						key,
						V()));

			return ret.first->second;
		}

		// lookup
		iterator find(const K& key)
		{
			return _ht.Find(key);
		}

		size_t count(const K& key)
		{
			return _ht.Count(key);
		}

		// modify
		std::pair<iterator, bool>
			insert(
				const std::pair<K, V>& value)
		{
			return _ht.Insert(value);
		}

		bool erase(const K& key)
		{
			return _ht.Erase(key);
		}

		// bucket
		size_t bucket_count() const
		{
			return _ht.BucketCount();
		}

		size_t bucket_size(
			const K& key) const
		{
			return _ht.BucketSize(key);
		}

	private:

		HT _ht;
	};
}
int main()
{

	bit::unordered_map<string,int>m;
	m.insert({ "苹果", 1 });
	m.insert({ "香蕉", 2 });
	m.insert({ "西瓜", 3 });

	m["苹果"]++;
	m["葡萄"] = 10;

	for (auto it = m.begin();
		it != m.end();
		++it)
	{
		std::cout
			<< it->first
			<< ":"
			<< it->second
			<< std::endl;
	}
}