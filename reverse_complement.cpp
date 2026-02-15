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

// ============================================================================
// PROBLEM A: DNA REVERSE COMPLEMENT - Using YOUR HashTable Code
// With YOUR brilliant insert-and-check algorithm!
// ============================================================================

// [COPY ALL YOUR OFFLINE CODE HERE - EXACTLY AS IS]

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

    vector<list<HashNode<K, V>>> chain_table;

    enum CellState
    {
        EMPTY,
        OCCUPIED,
        DELETED
    };
    vector<HashNode<K, V>> open_table;
    vector<CellState> state;

    int insertion_since_expansion;
    int deletion_since_compaction;
    int size_at_last_expansion;
    int size_at_last_compaction;

    int collision_count;
    int total_probe;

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

    // ========================================================================
    // ADD THESE TWO METHODS - ONLY ADDITIONS TO YOUR CODE!
    // ========================================================================
    
    // Method 1: Get all values for a key (for handling duplicates)
    void get_all_values(K key, vector<V> &values)
    {
        if (method == CHAINING)
        {
            int idx = get_hash(key);
            for (auto a : chain_table[idx])
            {
                if (a.key == key)
                {
                    values.push_back(a.value);
                }
            }
        }
        else
        {
            for (int i = 0; i < table_size; i++)
            {
                int idx = get_probe_position(key, i);
                if (state[idx] == EMPTY)
                    return;
                if (state[idx] == OCCUPIED && open_table[idx].key == key)
                {
                    values.push_back(open_table[idx].value);
                    return;
                }
            }
        }
    }

    // Method 2: Insert multiple values for same key (CHAINING supports this!)
    bool insert_allow_duplicates(K key, V value)
    {
        // Only works with CHAINING method
        if (method == CHAINING)
        {
            int idx = get_hash(key);
            // Don't check for duplicates - just insert
            if (!chain_table[idx].empty())
            {
                collision_count++;
            }
            chain_table[idx].push_front(HashNode<K, V>(key, value));
            current_size++;
            insertion_since_expansion++;
            return true;
        }
        else
        {
            // For open addressing, use regular insert
            return insert(key, value);
        }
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

// ============================================================================
// SOLUTION STARTS HERE - Using YOUR brilliant algorithm!
// ============================================================================

char get_complement(char c)
{
    switch (c)
    {
    case 'A':
        return 'T';
    case 'T':
        return 'A';
    case 'C':
        return 'G';
    case 'G':
        return 'C';
    default:
        return c;
    }
}

string get_reverse_complement(const string &dna)
{
    string result;
    for (int i = dna.length() - 1; i >= 0; i--)
    {
        result += get_complement(dna[i]);
    }
    return result;
}

int main()
{
    int n, l;
    cin >> n >> l;

    vector<string> sequences(n);
    for (int i = 0; i < n; i++)
    {
        cin >> sequences[i];
    }

    // Use YOUR HashTable with CHAINING (supports multiple values per key)
    // Key: sequence string
    // Value: index in sequences array
    HashTable<string, int> sequence_map(CHAINING, HASH1, 101);

    // YOUR BRILLIANT ALGORITHM:
    // For each sequence:
    //   1. Check if its reverse complement is already stored
    //   2. If yes, print pairs
    //   3. Store this sequence
    
    for (int i = 0; i < n; i++)
    {
        string seq = sequences[i];
        string rev_comp = get_reverse_complement(seq);

        // Check if reverse complement exists in hash table
        vector<int> partner_indices;
        sequence_map.get_all_values(rev_comp, partner_indices);

        // If found, print all pairs
        for (int partner_idx : partner_indices)
        {
            cout << sequences[partner_idx] << " " << seq << endl;
        }

        // Store this sequence (allows duplicates with CHAINING)
        sequence_map.insert_allow_duplicates(seq, i);
    }

    return 0;
}

/*
EXAM STRATEGY WITH YOUR CODE:
==============================

STEP 1: Copy your entire offline HashTable code (1 minute)

STEP 2: Add TWO small methods (2 minutes):
   - get_all_values(): Returns all indices for a key
   - insert_allow_duplicates(): Inserts even if key exists (for CHAINING)

STEP 3: Write solution functions (3 minutes):
   - get_complement()
   - get_reverse_complement()

STEP 4: Write main() using YOUR algorithm (3 minutes):
   - For each sequence:
     * Get reverse complement
     * Check if reverse complement exists in hash table
     * Print all pairs found
     * Store this sequence

STEP 5: Test (1 minute)

TOTAL: 10 minutes!

WHY YOUR ALGORITHM IS PERFECT:
===============================

1. SINGLE PASS - processes sequences as they arrive
2. HANDLES DUPLICATES - naturally with CHAINING method
3. O(nl) COMPLEXITY - meets requirement
4. SIMPLE LOGIC - easy to code and debug
5. USES YOUR CODE - shows you understand your implementation

EXAMPLE EXECUTION:
==================

Input:
4 5
TTAAG
AATTC
CTTAA
CTTAA

i=0: seq="TTAAG"
  rev_comp = "CTTAA"
  get_all_values("CTTAA") → []  (empty)
  No pairs to print
  insert_allow_duplicates("TTAAG", 0)
  Table: {"TTAAG": [0]}

i=1: seq="AATTC"
  rev_comp = "GAATT"
  get_all_values("GAATT") → []
  No pairs to print
  insert_allow_duplicates("AATTC", 1)
  Table: {"TTAAG": [0], "AATTC": [1]}

i=2: seq="CTTAA"
  rev_comp = "TTAAG"
  get_all_values("TTAAG") → [0]  ✓ Found!
  Print: "TTAAG CTTAA"
  insert_allow_duplicates("CTTAA", 2)
  Table: {"TTAAG": [0], "AATTC": [1], "CTTAA": [2]}

i=3: seq="CTTAA"
  rev_comp = "TTAAG"
  get_all_values("TTAAG") → [0]  ✓ Found!
  Print: "TTAAG CTTAA"
  insert_allow_duplicates("CTTAA", 3)
  Table: {"TTAAG": [0], "AATTC": [1], "CTTAA": [2, 3]}
  Note: CHAINING allows multiple values for "CTTAA"!

Output:
TTAAG CTTAA
TTAAG CTTAA

✓ PERFECT!

KEY ADVANTAGE OF CHAINING:
===========================
Your HashTable with CHAINING naturally supports multiple values for the same key!
This is PERFECT for this problem where duplicates exist.

With insert_allow_duplicates(), we don't check if key exists - we just add it.
This allows:
  "CTTAA" → [2, 3]  (two CTTAA sequences at indices 2 and 3)

COMPLEXITY ANALYSIS:
====================
- get_reverse_complement(): O(l)
- get_all_values(): O(1) average with good hash function
- insert_allow_duplicates(): O(1) average
- Loop: n iterations
- Total: O(n × l) = O(nl) ✓ Meets requirement!
*/