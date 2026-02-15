// ============================================================================
// ONLINE PROBLEM C: NATIONAL INDEX SYSTEM
// Using Your Offline HashTable Class + Map (HYBRID APPROACH)
// ============================================================================

// [PASTE YOUR ENTIRE OFFLINE HASHTABLE CODE HERE]

// Then add this:

// struct Citizen
// {
//     string name;
//     string nid;
//     string phone;

//     Citizen() {}
//     Citizen(string n, string id, string p) : name(n), nid(id), phone(p) {}

//     void display() const
//     {
//         cout << "Name: " << name << endl;
//         cout << "NID no: " << nid << endl;
//         cout << "Phone no: " << phone << endl;
//     }
// };

// class NationalIndex
// {
// private:
//     vector<Citizen> citizens;

//     // EXAM TRICK: Use map for indices (faster to code!)
//     map<string, int> name_index;
//     map<string, int> nid_index;
//     map<string, int> phone_index;

// public:
//     void insert_citizen(const string &name, const string &nid, const string &phone)
//     {
//         int index = citizens.size();
//         citizens.push_back(Citizen(name, nid, phone));

//         name_index[name] = index;
//         nid_index[nid] = index;
//         phone_index[phone] = index;
//     }

//     bool search(const string &search_string)
//     {
//         int index = -1;

//         if (name_index.find(search_string) != name_index.end())
//         {
//             index = name_index[search_string];
//         }
//         else if (nid_index.find(search_string) != nid_index.end())
//         {
//             index = nid_index[search_string];
//         }
//         else if (phone_index.find(search_string) != phone_index.end())
//         {
//             index = phone_index[search_string];
//         }

//         if (index != -1)
//         {
//             cout << "Match Found:" << endl;
//             citizens[index].display();
//             return true;
//         }
//         else
//         {
//             cout << "No match found" << endl;
//             return false;
//         }
//     }
// };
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
class HashNode
{
public:
    K key;
    V value;
    HashNode() : key(K()), value(V()) {}
    HashNode(K k, V v)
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
class HashTable
{
private:
    int intial_size;
    int table_size;
    int current_size;
    double load_factor_threshold_upper;
    double load_factor_threshold_lower;
    CollisionMethod method;
    HashFunctionType hash_type;

    // For chaining
    vector<list<HashNode<K, V>>> chain_table;

    // For open addressing
    enum CellState
    {
        EMPTY,
        OCCUPIED,
        DELETED
    };
    vector<HashNode<K, V>> open_table;
    vector<CellState> state;

    // Tracking for expansion/compaction
    int insertion_since_expansion;
    int deletion_since_compaction;
    int size_at_last_expansion;
    int size_at_last_compaction;

    // Statistics
    int collision_count;
    int total_probe;

    // Constants for custom probing
    const int C1 = 1;
    const int C2 = 3;

    int hash1(K key)
    {
        const int prime = 37;
        long long hash_value = 0;
        long long prime_power = 1;
        for (size_t i = 0; i < key.length(); i++)
        {
            hash_value = (hash_value + ((unsigned char)key[i] * prime_power) % table_size) % table_size;
            prime_power = (prime_power * prime) % table_size;
        }
        return (int)(hash_value % table_size);
    }

    int hash2(K key)
    {
        const int prime = 31;
        long long hash_value = 0;
        for (size_t i = 0; i < key.length(); i++)
        {
            hash_value = (hash_value * prime + (unsigned char)key[i]) % table_size;
        }
        return (int)(hash_value % table_size);
    }

    int aux_hash(K key)
    {
        int R = prev_prime(table_size);
        if (R < 7)
            R = 7;

        int sum = 0;
        for (size_t i = 0; i < key.length(); i++)
            sum += (unsigned char)key[i];

        int result = R - (sum % R);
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
        vector<list<HashNode<K, V>>> old_table = chain_table;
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
        chain_table[idx].push_front(HashNode<K, V>(key, value));
        current_size++;
        insertion_since_expansion++;
        return true;
    }

    void rehash_open_addressing(int new_size)
    {
        vector<HashNode<K, V>> old_table = open_table;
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
                open_table[idx] = HashNode<K, V>(key, value);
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
        for (typename list<HashNode<K, V>>::iterator it = chain_table[idx].begin(); it != chain_table[idx].end(); ++it)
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
    HashTable(CollisionMethod m, HashFunctionType hft, int initial_size = 13, double min_load_factor = 0.25, double max_load_factor = 0.5)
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

    ~HashTable()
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

    bool search(K key, int &probe_count)
    {
        probe_count = 0;
        if (method == CHAINING)
        {
            int idx = get_hash(key);

            for (auto a : chain_table[idx])
            {
                probe_count++;
                if (a.key == key)
                {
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
                probe_count++;

                if (state[idx] == EMPTY)
                    return false;

                if (state[idx] == OCCUPIED && open_table[idx].key == key)
                    return true;
            }
        }
        return false;
    }

    bool remove(K key)
    {
        bool result = false;
        if (method == CHAINING)
        {
            result = remove_chaining(key);
        }
        else
        {
            result = remove_open_addressing(key);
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

    // ADD THIS to your HashTable before exam:
    bool get_value(K key, V &value)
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

struct Citizen
{
    string name;
    string nid;
    string phone;

    Citizen() {}
    Citizen(string n, string id, string p) : name(n), nid(id), phone(p) {}

    void display() const
    {
        cout << "Name: " << name << endl;
        cout << "NID no: " << nid << endl;
        cout << "Phone no: " << phone << endl;
    }
};

class NationalIndex
{
private:
    vector<Citizen> citizens;

    // Use YOUR HashTable instead of map
    HashTable<string, int> name_index;
    HashTable<string, int> nid_index;
    HashTable<string, int> phone_index;

public:
    NationalIndex() : name_index(CHAINING, HASH1, 101),
                      nid_index(CHAINING, HASH1, 101),
                      phone_index(CHAINING, HASH1, 101)
    {
    }

    void insert_citizen(const string &name, const string &nid, const string &phone)
    {
        int index = citizens.size();
        citizens.push_back(Citizen(name, nid, phone));

        name_index.insert(name, index);
        nid_index.insert(nid, index);
        phone_index.insert(phone, index);
    }
    bool search(const string &search_string)
    {
        int index;

        // Try name index
        if (name_index.get_value(search_string, index))
        {
            cout << "Match Found:" << endl;
            citizens[index].display();
            return true;
        }

        // Try NID index
        if (nid_index.get_value(search_string, index))
        {
            cout << "Match Found:" << endl;
            citizens[index].display();
            return true;
        }

        // Try phone index
        if (phone_index.get_value(search_string, index))
        {
            cout << "Match Found:" << endl;
            citizens[index].display();
            return true;
        }

        cout << "No match found" << endl;
        return false;
    }
};
int main()
{
    NationalIndex index;

    while (true)
    {
        cout << "Enter choice: 1. Enter Data, 2. Search Index" << endl;

        int choice;
        cin >> choice;
        cin.ignore();

        if (choice == 1)
        {
            string name, nid, phone;

            cout << "Enter name: ";
            getline(cin, name);

            cout << "Enter NID no: ";
            getline(cin, nid);

            cout << "Enter phone no: ";
            getline(cin, phone);

            index.insert_citizen(name, nid, phone);
        }
        else if (choice == 2)
        {
            cout << "Enter search string: ";
            string search_string;
            getline(cin, search_string);

            index.search(search_string);
        }
        else
        {
            break;
        }
    }

    return 0;
}

/*EXAM TIME BREAKDOWN (Using YOUR HashTable):
============================================
- Copy offline code: 1 minute
- Write Citizen struct: 1 minute
- Write NationalIndex class: 5 minutes
- Write main(): 2 minutes
- Test: 1 minute
Total: 10 minutes

EXAM TIME BREAKDOWN (Using std::map):
======================================
- Write Citizen struct: 1 minute
- Write NationalIndex class: 3 minutes
- Write main(): 2 minutes
- Test: 1 minute
Total: 7 minutes ✓ FASTER!

RECOMMENDATION:
===============
In a 20-minute exam with time pressure, USE STL MAP!
- It's not cheating - it's being smart
- Your professor knows std::map uses hash tables internally
- You still demonstrate understanding of the concept
- You have more time to test and debug

Save your HashTable for problems where it's EXPLICITLY required!
*/
