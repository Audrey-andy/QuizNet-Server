# QuizNet - Rapport de Corrections et Améliorations

## 1. Corrections des bugs critiques

### 1.1 Bug : Affichage incorrect du nombre total de questions

**Problème** : Le compteur de questions affichait toujours `/10` même si l'utilisateur avait configuré 20, 30 ou 50 questions.

**Symptôme** :
QUESTION 12/10 
QUESTION 13/10

**Cause** : Le nombre total de questions était codé en dur à 10 dans `game.py` au lieu d'être récupéré dynamiquement depuis les paramètres de la session.

**Solution** : Transmission du nombre de questions configuré depuis la session vers la boucle de jeu.

**Fichiers modifiés** : `session.py` et `game.py`

#### Dans `session.py` :

**Ajout d'un attribut** (ligne ~13) :
```python
def __init__(self, network_manager):
    self.network = network_manager
    self.session_id = None
    self.is_session_creator = False
    self.nb_questions = 10  # AJOUT : Valeur par défaut
```

**Stockage dans `waiting_room()`**  :
```python
print(f"   Questions: {current_session['nbQuestions']}")
print(f"   Thèmes: {', '.join(current_session.get('themeNames', []))}")

# AJOUT : Stocker le nombre de questions pour la boucle de jeu
self.nb_questions = current_session['nbQuestions']
print(f"[DEBUG] Nombre de questions configuré: {self.nb_questions}")

print(f"\n {current_session['nbPlayers']}/{current_session['maxPlayers']} joueurs")
```

#### Dans `game.py` :

**Modification de `game_loop()`** (ligne ~44) :
```python
# AVANT
total_questions = 10  # ← Valeur en dur !

# APRÈS
total_questions = getattr(self.session, 'nb_questions', 10)
print(f"[DEBUG] Partie de {total_questions} questions")
```

**Résultat** : L'affichage correspond maintenant au nombre réel de questions : `QUESTION 1/20`, `QUESTION 2/20`, etc.

---

### 1.2 Bug : Désynchronisation entre les clients (perte de la première question)

**Problème** : Dans une partie multi-joueurs, le créateur de la session recevait toutes les questions (Q1, Q2, Q3...) tandis que le joueur non-créateur ratait la première question et commençait directement à Q2 et était marquée timeout pour la première.

**Symptôme** :
```
Logs serveur :
[SESSION 1] Broadcast à 2 joueur(s): POST question/new
[SESSION 1]   → Envoi à Obi       
[SESSION 1]   → Envoi à Audrey    

Client créateur (Audrey) : Q1 → Q2 → Q3 
Client joueur (Obi) :      [Q1 perdue] → Q2 → Q3 
```

**Cause** : Le joueur non-créateur lisait le socket TCP dans la fonction `waiting_room()` pour détecter le démarrage de la partie. Lorsqu'il recevait les données (countdown + Q1), il les **consommait** du buffer puis lançait `game_loop()`. Résultat : Q1 était perdue car déjà lue.

**Flux problématique** :
1. Joueur attend dans `waiting_room()` → `recv(4096)` lit le socket
2. Serveur envoie : countdown (3, 2, 1) + Question 1
3. `recv()` lit TOUT dans le buffer
4. Code détecte "question/new" et lance `game_loop()`
5. `game_loop()` commence avec un buffer vide → Q1 a été consommée !
6. `game_loop()` reçoit Q2 comme première question

**Solution** : Le joueur non-créateur ne lit plus le socket dans `waiting_room()`. Il attend simplement quelques secondes puis lance `game_loop()` directement, qui gérera tous les messages depuis le début.

**Fichier** : `session.py`  
**Fonction** : `waiting_room()`  
**Ligne** : ~437-471

```python
# AVANT (code problématique)
# Si joueur normal
else:
    print("\n En attente que le créateur démarre...")
    
    # Écouter le socket TCP avec timeout
    self.network.tcp_socket.settimeout(2.0)
    
    max_wait = 120
    start_time = time.time()
    
    while time.time() - start_time < max_wait: 
        try:
            data = self.network.tcp_socket.recv(4096).decode().strip()  #  Consomme les messages !
            
            if data:
                if "question/new" in data or "session/started" in data:
                    print(" La partie commence !")
                    game_loop_callback()  
                    return False
        
        except Exception as e:
            if "timed out" not in str(e):
                print(f"\n Erreur: {e}")
                return False
            print(".", end="", flush=True)
    
    print("\n Timeout")
    return False

# APRÈS (correction)
# Si joueur normal
else:
    print("\n En attente que le créateur démarre...")
    print("   (Patientez quelques secondes...)")
    
    # CORRECTION: Ne pas lire le socket TCP ici
    # Sinon on consomme les premiers messages (countdown + Q1)
    # qui ne seront plus disponibles pour game_loop()
    
    # Petite pause pour laisser le serveur se préparer
    time.sleep(2)
    
    print("\n La partie va commencer !")
    game_loop_callback()  
    return False
```

**Résultat** : Les deux joueurs (créateur et non-créateur) reçoivent maintenant toutes les questions dans le bon ordre, sans perte de messages.

---
### 1.3 Bug : Langue non uniforme dans l'interface
**Problème**: L'interface mélangeait l'anglais et le français de manière incohérente, créant une expérience utilisateur peu professionnelle. Le professeur a demandé une uniformisation complète de la langue en français.
**Symptômes** :
1. You are the creator              ← Anglais
2. Assez de joueurs !               ← Français
3. Game Over!                       ← Anglais
4. WINNER: Alice                    ← Anglais

**Cause** : Développement incrémental sans attention portée à la cohérence linguistique. Certaines parties du code utilisaient des chaînes en anglais tandis que d'autres utilisaient le français.

**Solution** : Traduction systématique de tous les messages utilisateur en français pour une expérience homogène et professionnelle.
Fichiers modifiés : session.py et game.py

## 2. Tests de validation

### Test 1 : Compteur de questions

**Procédure** :
1. Créer une session avec 20 questions
2. Démarrer la partie
3. Observer l'affichage du compteur

**Résultat attendu** : 
```
QUESTION 1/20
QUESTION 2/20
...
QUESTION 20/20
```

### Test 2 : Synchronisation multi-joueurs

**Procédure** :
1. Lancer 2 clients
2. Client 1 (créateur) : Créer une session
3. Client 2 (joueur) : Rejoindre la session
4. Client 1 : Démarrer la partie
5. Observer que les deux clients reçoivent les mêmes questions

**Résultat attendu** :
```
Client 1 : Q1 → Q2 → Q3 → ...
Client 2 : Q1 → Q2 → Q3 → ...
```

### Test 3 : Uniformité de la langue française
**Procédure :**

1. Parcourir toute l'interface utilisateur (authentification, création de session, jeu, résultats)
2. Vérifier qu'aucun message en anglais n'est présent
3. Vérifier la cohérence des termes utilisés (pas de mélanges comme "OK"/"Éliminé")

**Résultat attendu :**

1. Tous les messages sont en français 
2. Terminologie cohérente dans toute l'application 
3. Expérience utilisateur professionnelle et homogène 
---