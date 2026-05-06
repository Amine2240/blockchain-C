/*
 * main.c  –  Menu interactif + point d'entrée du programme
 *
 *  Fonctionnalités :
 *   1. Afficher la blockchain
 *   2. Ajouter un bloc (avec transactions saisies)
 *   3. Valider la blockchain
 *   4. Tenter une modification (attaque)
 *   5. Afficher les répliques des nœuds
 *   6. Quitter
 */
#include "blockchain.h"
#include <unistd.h>

/* Déclarations externes (consensus.c) */
void replicas_init(void);
void replicas_destroy(void);
void replicas_broadcast(const Block *b);
int consensus_run(const Block *candidate, const char *expected_prev_hash);
Blockchain *get_node_chain(int i);

/* Déclaration externe (blockchain.c) */
extern Block *blockchain_genesis(void);

/* ─── Utilitaires de saisie ─── */
/**
 * read_line - Lit une ligne de texte depuis l'entrée standard
 * @buf: buffer de destination
 * @size: taille maximale à lire
 * @prompt: message affiché à l'utilisateur
 * Supprime le caractère de fin de ligne (\n)
 */
static void read_line(char *buf, int size, const char *prompt)
{
  printf("%s", prompt);
  fflush(stdout);
  if (fgets(buf, size, stdin))
  {
    buf[strcspn(buf, "\n")] = '\0';
  }
}

/**
 * read_double - Lit un nombre décimal depuis l'entrée standard
 * @prompt: message d'invite
 * Retourne: le nombre décimal converti
 */
static double read_double(const char *prompt)
{
  char buf[64];
  read_line(buf, sizeof(buf), prompt);
  return atof(buf);
}

/* ─── Saisie d'un bloc de transactions ─── */
/**
 * input_transactions - Collecte les transactions auprès de l'utilisateur
 * @txs: tableau où stocker les transactions
 * Retourne: nombre de transactions saisies (1 à MAX_TRANSACTIONS)
 * L'utilisateur peut saisir jusqu'à 8 transactions par bloc
 */
static int input_transactions(Transaction txs[])
{
  char buf[16];
  read_line(buf, sizeof(buf), "Nombre de transactions (1-8) : ");
  int n = atoi(buf);
  if (n < 1)
    n = 1;
  if (n > MAX_TRANSACTIONS)
    n = MAX_TRANSACTIONS;

  for (int i = 0; i < n; i++)
  {
    printf("  -- Transaction %d --\n", i + 1);
    read_line(txs[i].sender, MAX_ADDR, "    Émetteur  : ");
    read_line(txs[i].receiver, MAX_ADDR, "    Destinataire : ");
    txs[i].amount = read_double("    Montant (DZD) : ");
    txs[i].timestamp = time(NULL);
  }
  return n;
}

/* ─── Tentative de modification (attaque 51 %) ─── */
/**
 * tamper_demo - Démontre comment une attaque par modification est détectée
 * @bc: blockchain à attaquer
 *
 * Processus :
 *   1. Modifie volontairement une transaction dans le bloc #1
 *   2. Recalcule le merkle root (sans re-minage)
 *   3. Le hash devient invalide (PoW non respectée)
 *   4. La validation détecte la rupture du chaînage
 */
static void tamper_demo(Blockchain *bc)
{
  if (bc->length < 2)
  {
    printf("La chaîne est trop courte pour démontrer une attaque.\n");
    return;
  }

  /* Localiser le 2ème bloc */
  Block *target = bc->head->next;
  printf("\n[ATTAQUE] Modification du montant de la première transaction du bloc #%u\n",
         target->index);
  printf("  Avant : %.2f DZD\n", target->transactions[0].amount);
  target->transactions[0].amount = 999999.99;
  printf("  Après : %.2f DZD (falsifié)\n", target->transactions[0].amount);
  printf("\n[ATTAQUE] Recalcul du merkle root et hash du bloc falsifié...\n");

  /* Recalcul local (sans re-minage → hash cassé volontairement) */
  MerkleNode *root = merkle_build(target->transactions, target->tx_count);
  if (root)
  {
    strncpy(target->merkle_root, root->hash, HASH_SIZE);
    merkle_free(root);
  }
  /* On NE re-mine PAS → le hash ne correspondra plus */
  block_compute_hash(target, target->hash); /* hash recalculé sans PoW → chaîne cassée */

  printf("[ATTAQUE] Validation de la chaîne après modification :\n");
  int valid = blockchain_validate(bc);
  if (valid)
    printf("  → Chaîne VALIDE (attaque non détectée — ne devrait pas arriver !)\n");
  else
    printf("  → Chaîne INVALIDE ✓ L'attaque a été détectée par la validation.\n");
}

/* ─── Menu principal ─── */
static void menu(Blockchain *bc)
{
  char choice[8];
  int running = 1;

  while (running)
  {
    printf("\n╔══════════════════════════════════════╗\n");
    printf("║        BLOCKCHAIN  DEMO     ║\n");
    printf("╠══════════════════════════════════════╣\n");
    printf("║  1. Afficher la blockchain           ║\n");
    printf("║  2. Ajouter un bloc                  ║\n");
    printf("║  3. Valider la blockchain             ║\n");
    printf("║  4. Simuler une attaque (tamper)      ║\n");
    printf("║  5. Afficher les répliques nœuds      ║\n");
    printf("║  6. Quitter                           ║\n");
    printf("╚══════════════════════════════════════╝\n");
    read_line(choice, sizeof(choice), "Choix : ");

    switch (atoi(choice))
    {

    /* ── 1. Afficher ── */
    case 1:
      blockchain_print(bc);
      break;

    /* ── 2. Ajouter un bloc ── */
    case 2:
    {
      Transaction txs[MAX_TRANSACTIONS];
      int n = input_transactions(txs);

      const char *prev_hash = bc->tail ? bc->tail->hash
                                       : "0000000000000000000000000000000000000000000000000000000000000000";

      Block *candidate = block_create(bc->length, prev_hash, txs, n);

      /* Consensus avant ajout */
      int accepted = consensus_run(candidate, prev_hash);
      if (accepted)
      {
        blockchain_add(bc, candidate);
        replicas_broadcast(candidate);
        printf("[OK] Bloc #%u ajouté à la chaîne et répliqué.\n", candidate->index);
      }
      else
      {
        printf("[REJET] Le bloc n'a pas atteint le consensus. Supprimé.\n");
        free(candidate);
      }
      break;
    }

    /* ── 3. Valider ── */
    case 3:
      printf("\n[VALIDATION] Vérification de l'intégrité...\n");
      if (blockchain_validate(bc))
        printf("  → Blockchain intègre ✓\n");
      else
        printf("  → Blockchain corrompue ✗\n");
      break;

    /* ── 4. Attaque ── */
    case 4:
      tamper_demo(bc);
      break;

    /* ── 5. Répliques ── */
    case 5:
      for (int i = 0; i < MAX_NODES; i++)
      {
        Blockchain *nc = get_node_chain(i);
        printf("\n══ Nœud %d (%d blocs) ══\n", i, nc->length);
        const Block *cur = nc->head;
        while (cur)
        {
          printf("  Bloc #%u  hash=%.16s...\n", cur->index, cur->hash);
          cur = cur->next;
        }
      }
      break;

    /* ── 6. Quitter ── */
    case 6:
      running = 0;
      break;

    default:
      printf("Choix invalide.\n");
    }
  }
}

/* ─── Point d'entrée ─── */
int main(void)
{
  srand((unsigned)time(NULL));

  Blockchain bc;
  blockchain_init(&bc);
  replicas_init();

  /* Bloc genesis */
  printf("\n[INIT] Création du bloc genesis...\n");
  Block *gen = blockchain_genesis();
  blockchain_add(&bc, gen);
  replicas_broadcast(gen);

  /* Quelques blocs pré-chargés pour la démo */
  printf("\n[INIT] Ajout de blocs de démonstration...\n");
  {
    Transaction txs[2];
    strncpy(txs[0].sender, "Alice", MAX_ADDR);
    strncpy(txs[0].receiver, "Bob", MAX_ADDR);
    txs[0].amount = 5000.0;
    txs[0].timestamp = time(NULL);

    strncpy(txs[1].sender, "Bob", MAX_ADDR);
    strncpy(txs[1].receiver, "Charlie", MAX_ADDR);
    txs[1].amount = 1200.0;
    txs[1].timestamp = time(NULL);

    Block *b1 = block_create(1, gen->hash, txs, 2);
    if (consensus_run(b1, gen->hash))
    {
      blockchain_add(&bc, b1);
      replicas_broadcast(b1);
    }
    else
      free(b1);
  }
  {
    Transaction txs[1];
    strncpy(txs[0].sender, "Charlie", MAX_ADDR);
    strncpy(txs[0].receiver, "Diana", MAX_ADDR);
    txs[0].amount = 800.0;
    txs[0].timestamp = time(NULL);

    const char *ph = bc.tail->hash;
    Block *b2 = block_create(2, ph, txs, 1);
    if (consensus_run(b2, ph))
    {
      blockchain_add(&bc, b2);
      replicas_broadcast(b2);
    }
    else
      free(b2);
  }

  /* Menu interactif */
  menu(&bc);

  /* Nettoyage */
  blockchain_destroy(&bc);
  replicas_destroy();

  return 0;
}
