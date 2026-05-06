/*
 * block.c  –  Création, hachage, minage (PoW) et affichage des blocs
 */
#include "blockchain.h"

/* ─── Calcul du hash du bloc ─── */
void block_compute_hash(Block *b, char out[HASH_SIZE])
{
    char buf[4096];
    snprintf(buf, sizeof(buf),
             "%u%ld%s%s%u",
             b->index,
             (long)b->timestamp,
             b->prev_hash,
             b->merkle_root,
             b->nonce);
    sha256_hex(buf, strlen(buf), out);
}

/* ─── Preuve de travail (Proof of Work) ─── */
void block_mine(Block *b, int difficulty)
{
    char target[HASH_SIZE];
    memset(target, '0', difficulty);
    target[difficulty] = '\0';

    printf("  [PoW] Minage du bloc #%u (difficulté=%d)...\n", b->index, difficulty);

    b->nonce = 0;
    do {
        b->nonce++;
        block_compute_hash(b, b->hash);
    } while (strncmp(b->hash, target, difficulty) != 0);

    printf("  [PoW] Bloc #%u miné ! nonce=%u  hash=%.16s...\n",
           b->index, b->nonce, b->hash);
}

/* ─── Création d'un bloc ─── */
Block *block_create(uint32_t index, const char *prev_hash,
                    Transaction txs[], int tx_count)
{
    Block *b = calloc(1, sizeof(Block));
    b->index     = index;
    b->timestamp = time(NULL);
    b->tx_count  = tx_count;
    b->next      = NULL;

    memcpy(b->transactions, txs, tx_count * sizeof(Transaction));
    strncpy(b->prev_hash, prev_hash, HASH_SIZE - 1);
    b->prev_hash[HASH_SIZE - 1] = '\0';

    /* Merkle root */
    MerkleNode *root = merkle_build(b->transactions, b->tx_count);
    if (root) {
        strncpy(b->merkle_root, root->hash, HASH_SIZE - 1);
        b->merkle_root[HASH_SIZE - 1] = '\0';
        merkle_free(root);
    } else {
        strncpy(b->merkle_root, "0000000000000000000000000000000000000000000000000000000000000000", HASH_SIZE - 1);
        b->merkle_root[HASH_SIZE - 1] = '\0';
    }

    /* Minage */
    block_mine(b, DIFFICULTY);
    return b;
}

/* ─── Affichage ─── */
void block_print(const Block *b)
{
    char ts[32];
    struct tm *t = localtime(&b->timestamp);
    strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", t);

    printf("┌─────────────────────────────────────────────────────────┐\n");
    printf("│  Bloc #%-3u      %s                     │\n", b->index, ts);
    printf("├─────────────────────────────────────────────────────────┤\n");
    printf("│  prev_hash   : %.48s...  │\n", b->prev_hash);
    printf("│  merkle_root : %.48s...  │\n", b->merkle_root);
    printf("│  hash        : %.48s...  │\n", b->hash);
    printf("│  nonce       : %-10u                                │\n", b->nonce);
    printf("│  transactions: %-3d                                      │\n", b->tx_count);
    for (int i = 0; i < b->tx_count; i++) {
        const Transaction *tx = &b->transactions[i];
        printf("│    [%d] %-15s → %-15s  %.2f DZD     │\n",
               i+1, tx->sender, tx->receiver, tx->amount);
    }
    printf("└─────────────────────────────────────────────────────────┘\n");
}
