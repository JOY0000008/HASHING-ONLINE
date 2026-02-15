#include <iostream>
#include <iomanip>
#include <vector>
#include <list>
#include <string>
#include <cmath>
#include <algorithm>
#include <set>
#include <type_traits>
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

class IntegarGenerator
{
private:
    set<int> used;

public:
    IntegarGenerator()
    {
        srand(time(0));
    }

    int generate_integar()
    {
        return (int)rand()/1000;
    }

    int generate_unique_integar(int length)
    {
        int i;

        do
        {
            i = generate_integar();
        } while (used.count(i));

        used.insert(i);
        return i;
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

    int hash1(K key)
    {
        string kk=to_string(key);
            const int prime = 37;
            long long hash_value = 0;
            long long prime_power = 1;
            for (size_t i = 0; i < kk.size(); i++)
            {
                hash_value = (hash_value +
                              ((unsigned char)kk[i] * prime_power) % table_size) %
                             table_size;
                prime_power = (prime_power * prime) % table_size;
            }
            return hash_value % table_size;
       
    }

    int hash2(K key)
    {
        
          string kk=to_string(key);
            const int prime = 31;
            long long hash_value = 0;
            for (size_t i = 0; i < kk.size(); i++)
            {
                hash_value = (hash_value * prime +
                              (unsigned char)kk[i]) %
                             table_size;
            }
            return hash_value % table_size;
    
    }

    int aux_hash(K key)
    {
            string kk=to_string(key);
            int R = prev_prime(table_size);
            if (R < 7)
                R = 7;

            int sum = 0;
            for (size_t i = 0; i < kk.size(); i++)
                sum += (unsigned char)kk[i];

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

struct PerformanceMetrics
{
    int collisions;
    double avgHits;
    CollisionMethod method;
    HashFunctionType hash_type;

    PerformanceMetrics() : collisions(0), avgHits(0.0) {}
};

void evaluateHashTable(CollisionMethod method, HashFunctionType hashType,
                       const vector<int> &words, PerformanceMetrics &metrics)
{

    HashTable<int, int> ht(method, hashType);

    for (size_t i = 0; i < words.size(); i++)
    {
        int key = words[i];
        int val = i + 1;
        ht.insert(key, val);
    }

    metrics.collisions = ht.get_collision_count();

    vector<int> searchWords;
    vector<int> indices;
    for (size_t i = 0; i < words.size(); i++)
    {
        indices.push_back(i);
    }

    random_device rd;
    mt19937 g(rd());
    shuffle(indices.begin(), indices.end(), g);
    for (int i = 0; i < min(1000, (int)words.size()); i++)
    {
        searchWords.push_back(words[indices[i]]);
    }

    int totalHits = 0;
    for (const int &word : searchWords)
    {
        int probes = 0;
        int key = word;
        ht.search(key, probes);
        totalHits += probes;
    }

    metrics.avgHits = (double)totalHits / searchWords.size();
}

string getMethodName(CollisionMethod method)
{
    switch (method)
    {
    case CHAINING:
        return "Chaining Method";
    case DOUBLE_HASHING:
        return "Double Hashing";
    case CUSTOM_PROBING:
        return "Custom Probing";
    default:
        return "Unknown";
    }
}

void printResultsTable(const vector<vector<PerformanceMetrics>> &results)
{
    cout << "\n";
    cout << "================================================================================\n";
    cout << left << setw(25) << "Collision Resolution"
         << " | " << setw(24) << "Hash1"
         << " | " << setw(24) << "Hash2" << "\n";

    cout << left << setw(25) << "Method"
         << " | " << setw(12) << "Collisions"
         << setw(12) << "Avg Hits"
         << " | " << setw(12) << "Collisions"
         << setw(12) << "Avg Hits" << "\n";

    cout << "--------------------------------------------------------------------------------\n";

    CollisionMethod methods[] = {CHAINING, DOUBLE_HASHING, CUSTOM_PROBING};

    cout << fixed << setprecision(2);

    for (int i = 0; i < 3; i++)
    {
        cout << left << setw(25) << getMethodName(methods[i]) << " | ";

        // Hash1
        cout << left << setw(12) << results[i][0].collisions;
        cout << setw(12) << results[i][0].avgHits << " | ";

        // Hash2
        cout << left << setw(12) << results[i][1].collisions;
        cout << setw(12) << results[i][1].avgHits << "\n";
    }

    cout << "================================================================================\n";
}

int main()
{

    const int NUM_WORDS = 10000;
    const int WORD_LENGTH = 500;

    cout << "Generating " << NUM_WORDS << " unique words of length " << WORD_LENGTH << "...\n";

    IntegarGenerator generator;
    vector<int> integars;

    for (int i = 0; i < NUM_WORDS; i++)
    {
        int word = generator.generate_integar();
        integars.push_back(word);
    }

    vector<vector<PerformanceMetrics>> results(3, vector<PerformanceMetrics>(2));

    CollisionMethod methods[] = {CHAINING, DOUBLE_HASHING, CUSTOM_PROBING};
    HashFunctionType hashTypes[] = {HASH1, HASH2};

    for (int m = 0; m < 3; m++)
    {
        for (int h = 0; h < 2; h++)
        {

            evaluateHashTable(methods[m], hashTypes[h], integars, results[m][h]);
        }
    }

    printResultsTable(results);

    return 0;
}


//g++ -std=c++17 integar_test.cpp -o integar_test

/*
#include <type_traits>
int hash2(K key)
{
    if constexpr (is_same<K,string>::value)
    {
        const int prime = 31;
        long long hash_value = 0;
        for (size_t i = 0; i < key.length(); i++)
        {
            hash_value = (hash_value * prime + 
            (unsigned char)key[i]) % table_size;
        }
        return hash_value % table_size;
    }
    else
    {
        return (abs(key) * 31) % table_size;
    }
}

int hash2(K key)
{
    if constexpr (is_same<K,string>::value)
    {
        const int prime = 31;
        long long hash_value = 0;
        for (size_t i = 0; i < key.length(); i++)
        {
            hash_value = (hash_value * prime + 
            (unsigned char)key[i]) % table_size;
        }
        return hash_value % table_size;
    }
    else
    {
        return (abs(key) * 31) % table_size;
    }
}

int aux_hash(K key)
{
    if constexpr (is_same<K,string>::value)
    {
        int R = prev_prime(table_size);
        if (R < 7) R = 7;

        int sum = 0;
        for (size_t i = 0; i < key.length(); i++)
            sum += (unsigned char)key[i];

        int result = R - (sum % R);
        return (result == 0) ? 1 : result;
    }
    else
    {
        int R = prev_prime(table_size);
        if (R < 7) R = 7;

        return R - (abs(key) % R);
    }
}

 */
