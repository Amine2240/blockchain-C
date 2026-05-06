/*
 * blockchain.c  –  Gestion de la chaîne de blocs (liste chaînée)
 */
#include "blockchain.h"

/* ─── Initialisation ─── */
void blockchain_init(Blockchain *bc)
{
  bc->head = NULL;
  bc->tail = NULL;
  bc->length = 0;
  pthread_mutex_init(&bc->lock, NULL);
}

/* ─── Bloc genesis ─── */
static Block *genesis_block(void)
{
  Transaction txs[1];
  strncpy(txs[0].sender, "GENESIS", MAX_ADDR);
  strncpy(txs[0].receiver, "GENESIS", MAX_ADDR);
  txs[0].amount = 0.0;
  txs[0].timestamp = time(NULL);

  char zero_hash[HASH_SIZE];
  memset(zero_hash, '0', 64);
  zero_hash[64] = '\0';

  return block_create(0, zero_hash, txs, 1);
}

/* ─── Ajout d'un bloc ─── */
void blockchain_add(Blockchain *bc, Block *b)
{
  pthread_mutex_lock(&bc->lock);

  if (bc->head == NULL)
  {
    bc->head = b;
    bc->tail = b;
  }
  else
  {
    bc->tail->next = b;
    bc->tail = b;
  }
  bc->length++;

  pthread_mutex_unlock(&bc->lock);
}

/*
 * blockchain_validate  –  Vérifie l'intégrité de toute la chaîne.
 *   1. Hash de chaque bloc == recalcul
 *   2. prev_hash == hash du bloc précédent
 *   3. Merkle root cohérent avec les transactions
 *
 * Retourne 1 si valide, 0 sinon.
 *
 * Sécurité :
 *   - Détecte toute modification de transactions, nonce, ou timestamps
 *   - Détecte les ruptures du chaînage des blocs
 *   - Protège contre les attaques sans re-minage
 */
int blockchain_validate(const Blockchain *bc)
{
  const Block *cur = bc->head;
  if (!cur)
    return 1;

  while (cur)
  {
    /* 1 – Vérification du hash */
    char computed[HASH_SIZE];
    Block tmp = *cur; /* copie pour recalcul */
    block_compute_hash(&tmp, computed);
    if (strcmp(computed, cur->hash) != 0)
    {
      printf("[VALIDATION] ✗ Bloc #%u : hash invalide !\n", cur->index);
      return 0;
    }

    /* 2 – Chaînage prev_hash */
    if (cur->index > 0)
    { /* ignorer le block genesis */
      const Block *prev = bc->head;
      while (prev->next != cur)
        prev = prev->next; /*trouve le bloc précédent */
      if (strcmp(prev->hash, cur->prev_hash) != 0)
      {
        printf("[VALIDATION] ✗ Bloc #%u : prev_hash rompu !\n", cur->index);
        return 0;
      }
    }

    /* 3 – Merkle root */
    MerkleNode *root = merkle_build((Transaction *)cur->transactions, cur->tx_count);
    if (root)
    {
      if (strcmp(root->hash, cur->merkle_root) != 0)
      {
        printf("[VALIDATION] ✗ Bloc #%u : merkle root invalide !\n", cur->index);
        merkle_free(root);
        return 0;
      }
      merkle_free(root);
    }

    cur = cur->next;
  }
  return 1;
}

/* ─── Affichage de toute la chaîne ─── */
void blockchain_print(const Blockchain *bc)
{
  printf("\n══════════  BLOCKCHAIN (%d blocs)  ══════════\n\n", bc->length);
  const Block *cur = bc->head;
  while (cur)
  {
    block_print(cur);
    if (cur->next)
      printf("          ↓\n");
    cur = cur->next;
  }
  printf("\n");
}

/* ─── Libération ─── */
void blockchain_destroy(Blockchain *bc)
{
  Block *cur = bc->head;
  while (cur)
  {
    Block *next = cur->next;
    free(cur);
    cur = next;
  }
  bc->head = NULL;
  bc->tail = NULL;
  bc->length = 0;
  pthread_mutex_destroy(&bc->lock);
}

/* Exposer genesis pour main.c */
Block *blockchain_genesis(void) { return genesis_block(); }
