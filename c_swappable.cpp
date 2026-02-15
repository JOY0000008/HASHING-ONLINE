/*

Problem Statement

You are given an integer N and an array of integers
A = (A1, A2, ..., AN).

Your task is to determine the number of pairs of integers (i, j) that satisfy both of the following conditions:

1 <= i < j <= N

Ai != Aj

Input

The first line contains a single integer N.
The second line contains N integers A1, A2, ..., AN.

Output

Print a single integer — the number of pairs (i, j) such that
1 <= i < j <= N and Ai != Aj.

Constraints

1 <= N <= 200000
-10^9 <= Ai <= 10^9

This version will not break formatting when copied.

*/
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

class WordGenerator
{
private:
    set<string> used;

public:
    WordGenerator()
    {
        srand(time(0));
    }

    string generate_word(int length)
    {
        string word = "";

        for (int i = 0; i < length; i++)
        {
            char c = 'a' + rand() % 26;
            word += c;
        }

        return word;
    }

    string generate_unique_word(int length)
    {
        string word;

        do
        {
            word = generate_word(length);
        } while (used.count(word));

        used.insert(word);
        return word;
    }

    void reset()
    {
        used.clear();
    }
};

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

    int hash1(K k)
    {
        string key = to_string(k);
        const int prime = 37;
        long long hash_value = 0;
        long long prime_power = 1;
        for (int i = 0; i < key.size(); i++)
        {
            hash_value = (hash_value + ((unsigned char)key[i] * prime_power) % table_size) % table_size;
            prime_power = (prime_power * prime) % table_size;
        }
        return (int)(hash_value % table_size);
    }

    int hash2(K k)
    {
        string key = to_string(k);
        const int prime = 31;
        long long hash_value = 0;
        for (int i = 0; i < key.size(); i++)
        {
            hash_value = (hash_value * prime + (unsigned char)key[i]) % table_size;
        }
        return (int)(hash_value % table_size);
    }

    int aux_hash(K k)
    {
        string key = to_string(k);

        int R = prev_prime(table_size);
        if (R < 7)
            R = 7;

        int sum = 0;
        for (int i = 0; i < key.size(); i++)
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
        for (typename list<HashNode<K, V>>::iterator it = chain_table[idx].begin(); it != chain_table[idx].end(); ++it)
        {
            if (it->key == key)
            {
                it->value += 1;

                return true;
            }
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

    V get_value(K key)
    {
        int idx = get_hash(key);
        for (typename list<HashNode<K, V>>::iterator it = chain_table[idx].begin(); it != chain_table[idx].end(); ++it)
        {
            if (it->key == key)
            {
                return it->value;
            }
        }
        return V();
    }

    vector<V> get_all_value()
    {
        vector<V> res;
        for (int i = 0; i < table_size; i++)
        {
            for (typename list<HashNode<K, V>>::iterator it = chain_table[i].begin(); it != chain_table[i].end(); ++it)
            {
            
                res.push_back(it->value);
                
            }
        }
        return res;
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

int main() {
    int n;
    cin >> n;
    vector<int> input(n); // allocate size

    HashTable<int,int> ht(CHAINING,HASH1,101);

    for (int i = 0; i < n; i++) {
        cin >> input[i];
        ht.insert(input[i],1);  // insert each number
    }

    long long total = 1LL * n * (n - 1) / 2;
    long long duplicate = 0;

    vector<int> all_frequency = ht.get_all_value();

    for(auto f : all_frequency) {
        duplicate += 1LL * f * (f - 1) / 2;
    }

    cout << total - duplicate << endl;

    return 0;
}
