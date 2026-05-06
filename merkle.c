/*
 * merkle.c  –  Merkle Tree sur les transactions du bloc
 */
#include "blockchain.h"

/* ─── hash d'une transaction ─── */
static void tx_hash(const Transaction *tx, char out[HASH_SIZE])
{
    char buf[512];
    snprintf(buf, sizeof(buf), "%s%s%.6f%ld",
             tx->sender, tx->receiver, tx->amount, (long)tx->timestamp);
    sha256_hex(buf, strlen(buf), out);
}

/* ─── hash de la concaténation de deux hashs ─── */
static void combine_hash(const char *left, const char *right, char out[HASH_SIZE])
{
    char buf[HASH_SIZE * 2];
    snprintf(buf, sizeof(buf), "%s%s", left, right);
    sha256_hex(buf, strlen(buf), out);
}

/* ─── Créer un nœud feuille ─── */
static MerkleNode *new_node(const char *hash, MerkleNode *l, MerkleNode *r)
{
    MerkleNode *n = malloc(sizeof(MerkleNode));
    strncpy(n->hash, hash, HASH_SIZE);
    n->left  = l;
    n->right = r;
    return n;
}

/*
 * merkle_build  –  construit le Merkle Tree depuis un tableau de transactions.
 * Retourne la racine; son champ hash = merkle root.
 * Si n == 0, retourne NULL.
 */
MerkleNode *merkle_build(Transaction txs[], int n)
{
    if (n == 0) return NULL;

    /* Niveau 0 : feuilles */
    int cap = n;
    MerkleNode **level = malloc(cap * sizeof(MerkleNode*));

    for (int i = 0; i < n; i++) {
        char h[HASH_SIZE];
        tx_hash(&txs[i], h);
        level[i] = new_node(h, NULL, NULL);
    }

    /* Remontée par niveaux */
    while (cap > 1) {
        int new_cap = (cap + 1) / 2;
        MerkleNode **new_level = malloc(new_cap * sizeof(MerkleNode*));

        for (int i = 0; i < new_cap; i++) {
            int left_idx  = i * 2;
            int right_idx = left_idx + 1;

            /* duplication du dernier nœud si nombre impair */
            MerkleNode *left  = level[left_idx];
            MerkleNode *right = (right_idx < cap) ? level[right_idx] : level[left_idx];

            char combined[HASH_SIZE];
            combine_hash(left->hash, right->hash, combined);
            new_level[i] = new_node(combined, left, (right_idx < cap) ? right : NULL);
        }

        free(level);
        level = new_level;
        cap   = new_cap;
    }

    MerkleNode *root = level[0];
    free(level);
    return root;
}

/* ─── Libération récursive ─── */
void merkle_free(MerkleNode *node)
{
    if (!node) return;
    merkle_free(node->left);
    merkle_free(node->right);
    free(node);
}
