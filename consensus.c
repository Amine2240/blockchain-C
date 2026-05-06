/*
 * consensus.c  –  Réplication multi-thread et mécanisme de consensus
 *
 *  Modèle :
 *  - MAX_NODES threads simulent des nœuds pair-à-pair.
 *  - Chaque nœud possède sa propre copie locale de la blockchain.
 *  - Lorsqu'un nouveau bloc est proposé, chaque nœud le valide.
 *  - Le consensus (majorité > 50 %) décide si le bloc est accepté.
 */
#include "blockchain.h"
#include <unistd.h>

/* ─── Copies locales des nœuds (simulées) ─── */
/* Chaque nœud du réseau P2P maintient une copie locale de la blockchain */
static Blockchain node_chains[MAX_NODES];                      /* node_chains[i] = blockchain du nœud i */
static int node_votes[MAX_NODES];                              /* 1 = nœud accepte le bloc, 0 = rejette */
static pthread_mutex_t vote_mutex = PTHREAD_MUTEX_INITIALIZER; /* protection d'accès concurrent */

/*
 * Modèle de consensus implémenté :
 *   1. Un bloc candidat est proposé au réseau
 *   2. Chaque nœud le valide en parallèle (thread indépendant)
 *   3. Chaque nœud vérifie :
 *      - Hash valide (PoW respectée)
 *      - Difficulté suffisante
 *      - Chaînage correct avec le bloc précédent
 *   4. Si majorité (> 50%), le bloc est accepté par tous
 *   5. Sinon, le bloc est rejeté par tous
 *
 * Sécurité : Protection contre l'attaque 51% dans ce contexte simplifié
 */

/* ─── Initialiser toutes les répliques ─── */
void replicas_init(void)
{
  for (int i = 0; i < MAX_NODES; i++)
  {
    blockchain_init(&node_chains[i]);
  }
}

/* Getter pour accès externe */
Blockchain *get_node_chain(int i) { return &node_chains[i]; }

void replicas_destroy(void)
{
  for (int i = 0; i < MAX_NODES; i++)
  {
    blockchain_destroy(&node_chains[i]);
  }
}

/* ─── Synchroniser un bloc vers tous les nœuds ─── */
static Block *clone_block(const Block *src)
{
  Block *b = malloc(sizeof(Block));
  *b = *src;
  b->next = NULL;
  return b;
}

void replicas_broadcast(const Block *b)
{
  printf("\n[RÉSEAU] Diffusion du bloc #%u vers %d nœuds...\n", b->index, MAX_NODES);
  for (int i = 0; i < MAX_NODES; i++)
  {
    blockchain_add(&node_chains[i], clone_block(b));
    printf("  Nœud %d : bloc reçu et ajouté.\n", i);
  }
}

/* ─── Thread nœud : valide un bloc candidat et vote ─── */
typedef struct
{
  int node_id;
  const Block *candidate;
  const char *expected_prev_hash;
} VoteArgs;

static void *node_validate_thread(void *arg)
{
  VoteArgs *va = (VoteArgs *)arg;

  /* Simulation d'un délai réseau aléatoire */
  usleep((rand() % 300 + 50) * 1000);

  int vote = 1;

  /* Règle 1 : le hash du candidat doit être valide */
  char computed[HASH_SIZE];
  Block tmp = *va->candidate;
  block_compute_hash(&tmp, computed);
  if (strcmp(computed, va->candidate->hash) != 0)
  { /* Si différent → bloc modifié*/
    printf("  [Nœud %d] ✗ Hash invalide → REJET\n", va->node_id);
    vote = 0;
  }

  /* Règle 2 : difficulté de minage respectée */
  if (vote)
  {
    for (int i = 0; i < DIFFICULTY; i++)
    {
      if (va->candidate->hash[i] != '0')
      {
        printf("  [Nœud %d] ✗ PoW insuffisante → REJET\n", va->node_id);
        vote = 0;
        break;
      }
    }
  }

  /* Règle 3 : prev_hash cohérent */
  if (vote && strcmp(va->candidate->prev_hash, va->expected_prev_hash) != 0)
  {
    printf("  [Nœud %d] ✗ prev_hash incohérent → REJET\n", va->node_id);
    vote = 0;
  }

  if (vote)
    printf("  [Nœud %d] ✓ Bloc valide → ACCEPTATION\n", va->node_id);

  pthread_mutex_lock(&vote_mutex);
  node_votes[va->node_id] = vote;
  pthread_mutex_unlock(&vote_mutex);

  free(va);
  return NULL;
}

/*
 * consensus_run  –  Lance MAX_NODES threads de validation.
 *   Retourne 1 si majorité accepte, 0 sinon.
 */
int consensus_run(const Block *candidate, const char *expected_prev_hash)
{
  pthread_t threads[MAX_NODES];
  memset(node_votes, 0, sizeof(node_votes));

  printf("\n[CONSENSUS] Démarrage du vote sur le bloc #%u (%d nœuds)\n",
         candidate->index, MAX_NODES);

  for (int i = 0; i < MAX_NODES; i++)
  {
    VoteArgs *va = malloc(sizeof(VoteArgs));
    va->node_id = i;
    va->candidate = candidate;
    va->expected_prev_hash = expected_prev_hash;
    pthread_create(&threads[i], NULL, node_validate_thread, va);
  }

  for (int i = 0; i < MAX_NODES; i++)
    pthread_join(threads[i], NULL);

  int yes = 0;
  for (int i = 0; i < MAX_NODES; i++)
    yes += node_votes[i];

  printf("[CONSENSUS] Résultat : %d/%d votes positifs → %s\n",
         yes, MAX_NODES,
         yes > MAX_NODES / 2 ? "BLOC ACCEPTÉ ✓" : "BLOC REJETÉ ✗");

  return yes > MAX_NODES / 2;
}
