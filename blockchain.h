#ifndef BLOCKCHAIN_H
#define BLOCKCHAIN_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <pthread.h>

/* ─── Constantes ─── */
#define MAX_TRANSACTIONS  8
#define HASH_SIZE         65     /* SHA-256 hex + '\0' */
#define MAX_NODES         4      /* threads simulant les nœuds */
#define DIFFICULTY        2      /* nombre de zéros en tête pour la PoW */
#define MAX_ADDR          64
// #define MAX_CHAIN         64 /* nombre maximum de blocs dans une chaîne */

/* ─── Transaction ─── */
typedef struct {
    char   sender[MAX_ADDR];
    char   receiver[MAX_ADDR];
    double amount;
    time_t timestamp;
} Transaction;

/* ─── Nœud du Merkle Tree ─── */
typedef struct MerkleNode {
    char              hash[HASH_SIZE];
    struct MerkleNode *left;
    struct MerkleNode *right;
} MerkleNode;

/* ─── Block ─── */
typedef struct Block {
    uint32_t     index;
    time_t       timestamp;
    Transaction  transactions[MAX_TRANSACTIONS];
    int          tx_count;
    char         prev_hash[HASH_SIZE];
    char         merkle_root[HASH_SIZE];
    char         hash[HASH_SIZE];
    uint32_t     nonce;
    struct Block *next;
} Block;

/* ─── Blockchain ─── */
typedef struct {
    Block        *head;
    Block        *tail;
    int           length;
    pthread_mutex_t lock;
} Blockchain;

/* ─── Prototypes ─── */

/* sha256 */
void sha256_hex(const char *input, size_t len, char out[HASH_SIZE]);

/* merkle */
MerkleNode *merkle_build(Transaction txs[], int n);
void        merkle_free(MerkleNode *node);

/* block */
Block *block_create(uint32_t index, const char *prev_hash,
                    Transaction txs[], int tx_count);
void   block_compute_hash(Block *b, char out[HASH_SIZE]);
void   block_mine(Block *b, int difficulty);
void   block_print(const Block *b);

/* blockchain */
void        blockchain_init(Blockchain *bc);
void        blockchain_add(Blockchain *bc, Block *b);
int         blockchain_validate(const Blockchain *bc);
void        blockchain_print(const Blockchain *bc);
void        blockchain_destroy(Blockchain *bc);

/* consensus / réplication */
typedef struct {
    Blockchain *bc;
    int         node_id;
    Block      *pending;
} NodeArgs;

void *node_run(void *arg);
int   consensus_vote(Blockchain *replicas[], int n, const Block *candidate);

/* interaction */
void interactive_menu(Blockchain *bc);

#endif /* BLOCKCHAIN_H */
