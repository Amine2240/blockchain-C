# Blockchain - Travaux Pratiques

## Vue d'ensemble

Ce projet implémente une **blockchain fonctionnelle en C pur** avec les éléments clés d'une véritable cryptomonnaie:
- ✅ **Blocks** avec transactions et métadonnées
- ✅ **Merkle Tree** pour l'intégrité des transactions
- ✅ **Proof of Work (PoW)** - minage avec difficulté configurable
- ✅ **Chaînage cryptographique** (hash → prev_hash)
- ✅ **SHA-256** implémentation pure C (RFC 6234)
- ✅ **Consensus multi-thread** - validation distribuée par majorité
- ✅ **Validation complète** - détection des modifications malveillantes
- ✅ **Menu interactif** - gestion de la blockchain en temps réel

---

## Architecture

```
┌─────────────────────────────────────────────────────────┐
│                    BLOCKCHAIN                           │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐              │
│  │ Block 0  │→ │ Block 1  │→ │ Block 2  │→ ...         │
│  │(Genesis) │  │ (2 txs)  │  │ (1 tx)   │              │
│  └──────────┘  └──────────┘  └──────────┘              │
└─────────────────────────────────────────────────────────┘
        ↓              ↓              ↓
   Réplication   Réplication   Réplication
        ↓              ↓              ↓
    Nœud 0        Nœud 1        Nœud 2
   [Copie 0]    [Copie 1]    [Copie 2]
```

---

## Structure des fichiers

| Fichier | Rôle |
|---------|------|
| `block.c` / `block.h` | Création, hachage, minage des blocs (PoW) |
| `blockchain.c` | Gestion de la chaîne (liste chaînée), validation |
| `consensus.c` | Réplication multi-thread, mécanisme de consensus |
| `merkle.c` | Construction du Merkle Tree pour les transactions |
| `sha256.c` | Implémentation SHA-256 pure C (aucune dépendance) |
| `main.c` | Menu interactif et point d'entrée |
| `Makefile` | Compilation automatique avec threading |

---

## Concepts clés

### 1. **Block (Bloc)**

Un bloc contient:
```c
typedef struct Block {
    uint32_t index;               // Numéro du bloc
    time_t timestamp;             // Date/heure de création
    Transaction transactions[8];   // Jusqu'à 8 transactions
    int tx_count;                 // Nombre réel de transactions
    char prev_hash[65];           // Hash du bloc précédent (chaînage)
    char merkle_root[65];         // Racine du Merkle Tree
    char hash[65];                // Hash du bloc (résultat du PoW)
    uint32_t nonce;               // Nombre trouvé par le PoW
    struct Block *next;           // Pointeur au bloc suivant
} Block;
```

**Flux de création d'un bloc:**
1. Collecte des transactions
2. Construction du Merkle Tree → merkle_root
3. Minage (PoW) : trouvez un nonce tel que SHA256(bloc) commence par N zéros
4. Chaînage : prev_hash = hash du bloc précédent

### 2. **Proof of Work (PoW)**

```c
void block_mine(Block *b, int difficulty)
{
    char target[HASH_SIZE];
    memset(target, '0', difficulty);  // Cible : "00" pour difficulté=2
    target[difficulty] = '\0';
    
    b->nonce = 0;
    do {
        b->nonce++;
        block_compute_hash(b, b->hash);
    } while (strncmp(b->hash, target, difficulty) != 0);
}
```

**Exemple avec difficulté = 2:**
- Hash valide : `00abc123...`
- Hash invalide : `01abc123...` ou `10abc123...`

### 3. **Merkle Tree**

Structure d'arbre pour résumer toutes les transactions d'un bloc:
```
          Merkle Root
           /      \
        H(01)    H(23)
        /  \      /  \
      H0  H1    H2  H3
      |   |     |   |
     TX0 TX1   TX2 TX3
```

**Avantage:** Modification d'une seule transaction invalide tout le bloc!

### 4. **Validation**

La blockchain vérifie:
1. ✅ **Hash valide** : recalcul du hash = hash stocké
2. ✅ **PoW respectée** : nombre de zéros en tête suffisant
3. ✅ **Chaînage** : prev_hash du bloc N = hash du bloc N-1
4. ✅ **Merkle root** : racine = résumé des transactions

**Protection:** Une modification quelconque → validation échoue

### 5. **Consensus multi-thread**

Lorsqu'un nouveau bloc est proposé:
1. **4 threads** représentent 4 nœuds du réseau
2. Chaque nœud valide **indépendamment** (simu. latence réseau)
3. Chaque nœud vote : accepte (1) ou rejette (0)
4. **Décision finale:** majorité > 50% → bloc accepté par tous
5. **Résultat:** réplication automatique sur tous les nœuds

---

## Compilation et exécution

### Prérequis
- GCC compilateur C
- POSIX threads (pthread)
- Linux/macOS/Windows (WSL)

### Compilation
```bash
make
```

Cela génère `blockchain_sim` avec les flags:
- `-Wall -Wextra` : tous les avertissements
- `-pthread` : support multi-threading
- `-O2` : optimisations

### Exécution
```bash
./blockchain_sim
```

### Nettoyage
```bash
make clean
```

---

## Menu interactif

Au lancement du programme:

```
╔══════════════════════════════════════╗
║        BLOCKCHAIN  DEMO              ║
╠══════════════════════════════════════╣
║  1. Afficher la blockchain           ║
║  2. Ajouter un bloc                  ║
║  3. Valider la blockchain            ║
║  4. Simuler une attaque (tamper)     ║
║  5. Afficher les répliques nœuds     ║
║  6. Quitter                          ║
╚══════════════════════════════════════╝
```

### Fonctionnalités

**1. Afficher la blockchain**
- Affiche tous les blocs avec formatage
- Montre index, timestamp, transactions, hashes

**2. Ajouter un bloc**
- Saisie du nombre de transactions (1-8)
- Entrée : émetteur, destinataire, montant (DZD)
- Minage automatique (peut prendre quelques secondes)
- Consensus multi-thread avant intégration
- Réplication sur les 4 nœuds

**3. Valider la blockchain**
- Vérifie tous les blocs
- Détecte modifications, ruptures de chaînage
- Résultat : VALIDE ✓ ou INVALIDE ✗

**4. Simuler une attaque**
- Modifie volontairement une transaction du bloc #1
- Recalcule partiellement (sans re-minage)
- Validation détecte l'attaque

**5. Afficher les répliques nœuds**
- Montre la blockchain de chaque nœud
- Vérifie que tous les nœuds ont la même chaîne

**6. Quitter**
- Nettoyage mémoire automatique

---

## Exemple de session

### Étape 1 : Bloc genesis
```
[INIT] Création du bloc genesis...
  [PoW] Minage du bloc #0 (difficulté=2)...
  [PoW] Bloc #0 miné ! nonce=45  hash=00a7f3c2...
```

### Étape 2 : Ajout d'un bloc (menu option 2)
```
Nombre de transactions (1-8) : 2
  -- Transaction 1 --
    Émetteur  : Alice
    Destinataire : Bob
    Montant (DZD) : 5000.0
  -- Transaction 2 --
    Émetteur  : Bob
    Destinataire : Charlie
    Montant (DZD) : 1200.0

  [PoW] Minage du bloc #1 (difficulté=2)...
  [PoW] Bloc #1 miné ! nonce=187  hash=003f9e4a...

[CONSENSUS] Démarrage du vote sur le bloc #1 (4 nœuds)
  [Nœud 0] ✓ Bloc valide → ACCEPTATION
  [Nœud 1] ✓ Bloc valide → ACCEPTATION
  [Nœud 2] ✓ Bloc valide → ACCEPTATION
  [Nœud 3] ✓ Bloc valide → ACCEPTATION
[CONSENSUS] Résultat : 4/4 votes positifs → BLOC ACCEPTÉ ✓

[RÉSEAU] Diffusion du bloc #1 vers 4 nœuds...
```

### Étape 3 : Attaque (menu option 4)
```
[ATTAQUE] Modification du montant de la première transaction du bloc #1
  Avant : 5000.00 DZD
  Après : 999999.99 DZD (falsifié)

[ATTAQUE] Validation de la chaîne après modification :
  → Chaîne INVALIDE ✓ L'attaque a été détectée par la validation.
```


