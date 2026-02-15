#include <iostream>
#include <iomanip>
#include <vector>
#include <list>
#include <string>
#include <cmath>
#include <algorithm>
#include <set>
#include <cstdlib>
#include <ctime>
#include <random>
#include <sstream>
using namespace std;

bool is_prime(int n)
{
    if (n <= 1)
        return false;
    if (n == 2 || n == 3)
        return true;
    for (int i = 2; i * i <= n; i++)
    {
        if (n % i == 0)
            return false;
    }
    return true;
}

int next_prime(int n)
{
    if (n <= 1)
        return 2;
    int prime = n;
    while (true)
    {
        prime++;
        if (is_prime(prime))
            return prime;
    }
    return -1;
}

int prev_prime(int n)
{
    if (n <= 3)
        return 2;
    int prime = n;
    while (true)
    {
        prime--;
        if (prime <= 2)
            return 2;
        if (is_prime(prime))
            return prime;
    }
    return -1;
}

template <class K, class V>
class HashNode_inner
{
public:
    K key;
    V value;
    HashNode_inner() : key(K()), value(V()) {}
    HashNode_inner(K k, V v)
    {
        this->key = k;
        this->value = v;
    }
};

enum CollisionMethod
{
    CHAINING,
    DOUBLE_HASHING,
    CUSTOM_PROBING
};

enum HashFunctionType
{
    HASH1,
    HASH2
};

template <class K, class V>
class HashTable_inner
{
private:
    int intial_size;
    int table_size;
    int current_size;
    double load_factor_threshold_upper;
    double load_factor_threshold_lower;
    CollisionMethod method;
    HashFunctionType hash_type;

    vector<list<HashNode_inner<K, V>>> chain_table;

    enum CellState
    {
        EMPTY,
        OCCUPIED,
        DELETED
    };
    vector<HashNode_inner<K, V>> open_table;
    vector<CellState> state;

    int insertion_since_expansion;
    int deletion_since_compaction;
    int size_at_last_expansion;
    int size_at_last_compaction;

    int collision_count;
    int total_probe;

    const int C1 = 1;
    const int C2 = 3;

    int hash1(int key)
    {
        return (key * 37) % table_size;
    }

    int hash2(int key)
    {
        return (key * 31) % table_size;
    }

    int aux_hash(int key)
    {
        int R = prev_prime(table_size);
        if (R < 7)
            R = 7;
        int result = R - (key % R);
        return (result == 0) ? 1 : result;
    }

    int get_hash(K key)
    {
        if (hash_type == HASH1)
            return hash1(key);
        return hash2(key);
    }

    int double_hash_probe(K key, int i)
    {
        return (get_hash(key) + i * aux_hash(key)) % table_size;
    }

    int custom_probe(K key, int i)
    {
        return (get_hash(key) + C1 * i * aux_hash(key) + C2 * i * i) % table_size;
    }

    int get_probe_position(K key, int i)
    {
        if (method == DOUBLE_HASHING)
            return double_hash_probe(key, i);
        else if (method == CUSTOM_PROBING)
            return custom_probe(key, i);
        return -1;
    }

    bool need_expansion()
    {
        double load_factor = (double)current_size / table_size;
        return load_factor > load_factor_threshold_upper && insertion_since_expansion >= size_at_last_expansion / 2;
    }

    bool need_compaction()
    {
        if (table_size <= intial_size)
            return false;
        double load_factor = (double)current_size / table_size;
        return load_factor < load_factor_threshold_lower && deletion_since_compaction >= size_at_last_compaction / 2;
    }

    void rehash_chaining(int new_size)
    {
        vector<list<HashNode_inner<K, V>>> old_table = chain_table;
        int old_size = table_size;

        table_size = new_size;
        chain_table.clear();
        chain_table.resize(new_size);
        current_size = 0;

        int saved_insertions = insertion_since_expansion;
        int saved_deletions = deletion_since_compaction;

        for (int i = 0; i < old_size; i++)
        {
            for (auto a : old_table[i])
            {
                insert_chaning(a.key, a.value);
            }
        }

        insertion_since_expansion = saved_insertions;
        deletion_since_compaction = saved_deletions;
    }

    bool insert_chaning(K key, V value)
    {
        int idx = get_hash(key);
        for (auto a : chain_table[idx])
        {
            if (a.key == key)
                return false;
        }
        if (!chain_table[idx].empty())
        {
            collision_count++;
        }
        chain_table[idx].push_front(HashNode_inner<K, V>(key, value));
        current_size++;
        insertion_since_expansion++;
        return true;
    }

    void rehash_open_addressing(int new_size)
    {
        vector<HashNode_inner<K, V>> old_table = open_table;
        vector<CellState> old_state = state;
        int old_size = table_size;
        table_size = new_size;

        open_table.clear();
        state.clear();
        open_table.resize(new_size);
        state.resize(new_size, EMPTY);
        current_size = 0;

        int saved_insertions = insertion_since_expansion;
        int saved_deletions = deletion_since_compaction;

        for (int i = 0; i < old_size; i++)
        {
            if (old_state[i] == OCCUPIED)
            {
                insert_open_addressing(old_table[i].key, old_table[i].value);
            }
        }

        insertion_since_expansion = saved_insertions;
        deletion_since_compaction = saved_deletions;
    }

    bool insert_open_addressing(K key, V value)
    {
        for (int i = 0; i < table_size; i++)
        {
            int idx = get_probe_position(key, i);
            if (state[idx] == OCCUPIED && open_table[idx].key == key)
                return false;
            if (state[idx] == DELETED || state[idx] == EMPTY)
            {
                collision_count += i;
                open_table[idx] = HashNode_inner<K, V>(key, value);
                state[idx] = OCCUPIED;
                current_size++;
                insertion_since_expansion++;
                return true;
            }
        }
        return false;
    }

    bool remove_chaining(K key)
    {
        int idx = get_hash(key);
        for (typename list<HashNode_inner<K, V>>::iterator it = chain_table[idx].begin(); it != chain_table[idx].end(); ++it)
        {
            if (it->key == key)
            {
                chain_table[idx].erase(it);
                current_size--;
                deletion_since_compaction++;
                return true;
            }
        }
        return false;
    }

    bool remove_open_addressing(K key)
    {
        for (int i = 0; i < table_size; i++)
        {
            int idx = get_probe_position(key, i);

            if (state[idx] == EMPTY)
                return false;

            if (state[idx] == OCCUPIED && open_table[idx].key == key)
            {
                state[idx] = DELETED;
                current_size--;
                deletion_since_compaction++;
                return true;
            }
        }
        return false;
    }

public:
    HashTable_inner(CollisionMethod m, HashFunctionType hft, int initial_size = 13, double min_load_factor = 0.25, double max_load_factor = 0.5)
    {
        this->intial_size = initial_size;
        this->table_size = initial_size;
        this->current_size = 0;

        this->total_probe = 0;
        this->collision_count = 0;

        this->insertion_since_expansion = 0;
        this->deletion_since_compaction = 0;
        this->size_at_last_expansion = table_size;
        this->size_at_last_compaction = table_size;

        this->method = m;
        this->hash_type = hft;

        this->load_factor_threshold_upper = max_load_factor;
        this->load_factor_threshold_lower = min_load_factor;

        if (method == CHAINING)
            chain_table.resize(table_size);
        else
        {
            open_table.resize(table_size);
            state.resize(table_size, EMPTY);
        }
    }

    ~HashTable_inner()
    {
    }

    bool insert(K key, V value)
    {
        bool result = false;
        if (method == CHAINING)
        {
            result = insert_chaning(key, value);
        }
        else
        {
            result = insert_open_addressing(key, value);
        }
        if (result && need_expansion())
        {
            int new_size = next_prime(2 * table_size);
            size_at_last_expansion = current_size;
            insertion_since_expansion = 0;
            if (method == CHAINING)
            {
                rehash_chaining(new_size);
            }
            else
            {
                rehash_open_addressing(new_size);
            }
        }
        return result;
    }

    bool search(K key, V &value)
    {
        if (method == CHAINING)
        {
            int idx = get_hash(key);

            for (auto a : chain_table[idx])
            {
                if (a.key == key)
                {
                    value = a.value;
                    return true;
                }
            }
            return false;
        }
        else
        {
            for (int i = 0; i < table_size; i++)
            {
                int idx = get_probe_position(key, i);

                if (state[idx] == EMPTY)
                    return false;

                if (state[idx] == OCCUPIED && open_table[idx].key == key)
                {
                    value = open_table[idx].value;
                    return true;
                }
            }
        }
        return false;
    }

    void print_all(vector<string> &output)
    {
        stringstream ss;
        bool first = true;
        
        if (method == CHAINING)
        {
            for (int i = 0; i < table_size; i++)
            {
                for (auto a : chain_table[i])
                {
                    if (!first)
                        ss << ", ";
                    ss << "(" << a.key << ", " << a.value << ")";
                    first = false;
                }
            }
        }
        else
        {
            for (int i = 0; i < table_size; i++)
            {
                if (state[i] == OCCUPIED)
                {
                    if (!first)
                        ss << ", ";
                    ss << "(" << open_table[i].key << ", " << open_table[i].value << ")";
                    first = false;
                }
            }
        }
        output.push_back(ss.str());
    }

    bool remove(K key, V &value)
    {
        bool result = false;
        if (method == CHAINING)
        {
            int idx = get_hash(key);
            for (typename list<HashNode_inner<K, V>>::iterator it = chain_table[idx].begin(); it != chain_table[idx].end(); ++it)
            {
                if (it->key == key)
                {
                    value = it->value;
                    chain_table[idx].erase(it);
                    current_size--;
                    deletion_since_compaction++;
                    result = true;
                    break;
                }
            }
        }
        else
        {
            for (int i = 0; i < table_size; i++)
            {
                int idx = get_probe_position(key, i);

                if (state[idx] == EMPTY)
                    return false;

                if (state[idx] == OCCUPIED && open_table[idx].key == key)
                {
                    value = open_table[idx].value;
                    state[idx] = DELETED;
                    current_size--;
                    deletion_since_compaction++;
                    result = true;
                    break;
                }
            }
        }

        if (result && need_compaction())
        {
            int new_size = prev_prime(table_size / 2);
            if (new_size >= intial_size)
            {
                size_at_last_compaction = current_size;
                deletion_since_compaction = 0;
                if (method == CHAINING)
                {
                    rehash_chaining(new_size);
                }
                else
                {
                    rehash_open_addressing(new_size);
                }
            }
        }
        return result;
    }

    int get_collision_count() const
    {
        return collision_count;
    }
    int get_current_size() const
    {
        return current_size;
    }
    int get_table_size() const
    {
        return table_size;
    }

    void reset_collision_count()
    {
        collision_count = 0;
    }
};

template <class K, class V, class T>
class HashNode_outer
{
public:
    K key;
    HashTable_inner<V, T> *hashtable_inner;
    HashNode_outer()
    {
        this->key = K();
        this->hashtable_inner = nullptr;
    }
};

template <class K, class V, class T>
class HashTable_outer
{
private:
    int intial_size;
    int table_size;
    int current_size;
    double load_factor_threshold_upper;
    double load_factor_threshold_lower;
    CollisionMethod method;
    HashFunctionType hash_type;

    enum CellState
    {
        EMPTY,
        OCCUPIED,
        DELETED
    };
    vector<HashNode_outer<K, V, T>> open_table;
    vector<CellState> state;

    int insertion_since_expansion;
    int deletion_since_compaction;
    int size_at_last_expansion;
    int size_at_last_compaction;

    int collision_count;
    int total_probe;

    const int C1 = 1;
    const int C2 = 3;

    int hash1(int key)
    {
        return (key * 37) % table_size;
    }

    int hash2(int key)
    {
        return (key * 31) % table_size;
    }

    int aux_hash(int key)
    {
        int R = prev_prime(table_size);
        if (R < 7)
            R = 7;
        int result = R - (key % R);
        return (result == 0) ? 1 : result;
    }

    int get_hash(K key)
    {
        if (hash_type == HASH1)
            return hash1(key);
        return hash2(key);
    }

    int double_hash_probe(K key, int i)
    {
        return (get_hash(key) + i * aux_hash(key)) % table_size;
    }

    int custom_probe(K key, int i)
    {
        return (get_hash(key) + C1 * i * aux_hash(key) + C2 * i * i) % table_size;
    }

    int get_probe_position(K key, int i)
    {
        if (method == DOUBLE_HASHING)
            return double_hash_probe(key, i);
        else if (method == CUSTOM_PROBING)
            return custom_probe(key, i);
        return -1;
    }

    bool need_expansion()
    {
        double load_factor = (double)current_size / table_size;
        return load_factor > load_factor_threshold_upper && insertion_since_expansion >= size_at_last_expansion / 2;
    }

    bool need_compaction()
    {
        if (table_size <= intial_size)
            return false;
        double load_factor = (double)current_size / table_size;
        return load_factor < load_factor_threshold_lower && deletion_since_compaction >= size_at_last_compaction / 2;
    }

    void rehash_open_addressing(int new_size)
    {
        vector<HashNode_outer<K, V, T>> old_table = open_table;
        vector<CellState> old_state = state;
        int old_size = table_size;
        table_size = new_size;

        open_table.clear();
        state.clear();
        open_table.resize(new_size);
        state.resize(new_size, EMPTY);
        current_size = 0;

        int saved_insertions = insertion_since_expansion;
        int saved_deletions = deletion_since_compaction;

        for (int i = 0; i < old_size; i++)
        {
            if (old_state[i] == OCCUPIED)
            {
                insert_open(old_table[i].key, old_table[i].hashtable_inner);
            }
        }

        insertion_since_expansion = saved_insertions;
        deletion_since_compaction = saved_deletions;
    }

    bool insert_open(K k, HashTable_inner<V, T> *inner)
    {
        for (int i = 0; i < table_size; i++)
        {
            int idx = get_probe_position(k, i);
            if (state[idx] == EMPTY)
            {
                collision_count += i;
                open_table[idx].key = k;
                open_table[idx].hashtable_inner = inner;
                state[idx] = OCCUPIED;
                current_size++;
                insertion_since_expansion++;
                return true;
            }
        }
        return false;
    }

    bool insert_open_addressing(K key, V user_id, T permission)
    {
        for (int i = 0; i < table_size; i++)
        {
            int idx = get_probe_position(key, i);
            if (state[idx] == OCCUPIED && open_table[idx].key == key)
            {
                open_table[idx].hashtable_inner->insert(user_id, permission);
                return true;
            }
            if (state[idx] == DELETED || state[idx] == EMPTY)
            {
                collision_count += i;
                open_table[idx].key = key;
                open_table[idx].hashtable_inner = new HashTable_inner<V, T>(DOUBLE_HASHING, HASH2, intial_size);
                open_table[idx].hashtable_inner->insert(user_id, permission);
                state[idx] = OCCUPIED;
                current_size++;
                insertion_since_expansion++;
                return true;
            }
        }
        return false;
    }

    bool remove_open_addressing(K key)
    {
        for (int i = 0; i < table_size; i++)
        {
            int idx = get_probe_position(key, i);

            if (state[idx] == EMPTY)
                return false;

            if (state[idx] == OCCUPIED && open_table[idx].key == key)
            {
                state[idx] = DELETED;
                current_size--;
                deletion_since_compaction++;
                return true;
            }
        }
        return false;
    }

public:
    HashTable_outer(CollisionMethod m, HashFunctionType hft, int initial_size = 13, double min_load_factor = 0.25, double max_load_factor = 0.5)
    {
        this->intial_size = initial_size;
        this->table_size = initial_size;
        this->current_size = 0;

        this->total_probe = 0;
        this->collision_count = 0;

        this->insertion_since_expansion = 0;
        this->deletion_since_compaction = 0;
        this->size_at_last_expansion = table_size;
        this->size_at_last_compaction = table_size;

        this->method = m;
        this->hash_type = hft;

        this->load_factor_threshold_upper = max_load_factor;
        this->load_factor_threshold_lower = min_load_factor;

        open_table.resize(table_size);
        state.resize(table_size, EMPTY);
    }

    ~HashTable_outer()
    {
        for (int i = 0; i < table_size; i++)
        {
            if (state[i] == OCCUPIED && open_table[i].hashtable_inner != nullptr)
            {
                delete open_table[i].hashtable_inner;
            }
        }
    }

    bool insert(K key, V user_id, T permission)
    {
        bool result = false;
        result = insert_open_addressing(key, user_id, permission);

        if (result && need_expansion())
        {
            int new_size = next_prime(2 * table_size);
            size_at_last_expansion = current_size;
            insertion_since_expansion = 0;
            rehash_open_addressing(new_size);
        }
        return result;
    }

    void search(K key, V user_id, vector<string> &output)
    {
        for (int i = 0; i < table_size; i++)
        {
            int idx = get_probe_position(key, i);

            if (state[idx] == EMPTY)
            {
                output.push_back("Group not found");
                return;
            }

            if (state[idx] == OCCUPIED && open_table[idx].key == key)
            {
                T permission;
                if (open_table[idx].hashtable_inner->search(user_id, permission))
                {
                    output.push_back(permission);
                }
                else
                {
                    stringstream ss;
                    ss << "User not found in group " << key;
                    output.push_back(ss.str());
                }
                return;
            }
        }
        output.push_back("Group not found");
    }

    void search_all(K key, vector<string> &output)
    {
        for (int i = 0; i < table_size; i++)
        {
            int idx = get_probe_position(key, i);

            if (state[idx] == EMPTY)
            {
                output.push_back("Group not found");
                return;
            }

            if (state[idx] == OCCUPIED && open_table[idx].key == key)
            {
                open_table[idx].hashtable_inner->print_all(output);
                return;
            }
        }
        output.push_back("Group not found");
    }

    void remove(K key, V user_id, vector<string> &output)
    {
        for (int i = 0; i < table_size; i++)
        {
            int idx = get_probe_position(key, i);

            if (state[idx] == EMPTY)
            {
                output.push_back("Group not found");
                return;
            }

            if (state[idx] == OCCUPIED && open_table[idx].key == key)
            {
                T permission;
                if (open_table[idx].hashtable_inner->remove(user_id, permission))
                {
                    stringstream ss;
                    ss << "(" << user_id << ", " << permission << ") deleted";
                    output.push_back(ss.str());
                }
                else
                {
                    stringstream ss;
                    ss << "User not found in group " << key;
                    output.push_back(ss.str());
                }
                return;
            }
        }
        output.push_back("Group not found");
    }

    int get_collision_count() const
    {
        return collision_count;
    }
    int get_current_size() const
    {
        return current_size;
    }
    int get_table_size() const
    {
        return table_size;
    }

    void reset_collision_count()
    {
        collision_count = 0;
    }
};

int main()
{
    int n, q;
    cin >> n >> q;
    cin.ignore();

    HashTable_outer<int, int, string> ht(CUSTOM_PROBING, HASH2, n);
    
    // Store all outputs
    vector<string> outputs;

    for (int i = 0; i < q; i++)
    {
        string line;
        getline(cin, line);

        stringstream ss(line);
        string operation;
        ss >> operation;

        if (operation == "INSERT")
        {
            int group_id, user_id;
            string permission;
            ss >> group_id >> user_id >> permission;
            ht.insert(group_id, user_id, permission);
        }
        else if (operation == "SEARCH")
        {
            int group_id;
            ss >> group_id;

            string temp;
            ss >> temp;
            if (!temp.empty())
            {
                int user_id = stoi(temp);
                ht.search(group_id, user_id, outputs);
            }
            else
            {
                ht.search_all(group_id, outputs);
            }
        }
        else if (operation == "DELETE")
        {
            int group_id, user_id;
            ss >> group_id >> user_id;
            ht.remove(group_id, user_id, outputs);
        }
    }

    // Print all outputs at once
    for (const string &output : outputs)
    {
        cout << output << endl;
    }

    return 0;
}