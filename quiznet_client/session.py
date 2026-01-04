#!/usr/bin/env python3
"""
QuizNet Client - Module gestion des sessions
Groupe N: Adjada Obine, Manal El Moundif
"""
import time
import sys

class SessionManager:
    """Gère la création, recherche et gestion des sessions de quiz"""
    
    def __init__(self, network_manager):
        self.network = network_manager
        self.session_id = None
        self.is_session_creator = False
        self.nb_questions = 10
    
    def get_themes(self):
        """Récupère la liste des thèmes"""
        response = self.network.send_request("GET themes/list")
        if response and response.get("statut") == "200":
            themes = response.get("themes", [])
            return themes
        return []
    
    def get_sessions_list(self):
        try:
            response = self.network.send_request("GET sessions/list")
            if response and response.get("statut") == "200":
                sessions = response.get("sessions", [])
                return sessions
            return []
        except Exception as e:
            print(f" Erreur réseau: {e}")
            return []
    
    def validate_session_params(self, name, theme_ids, difficulty, nb_questions, time_limit, mode, max_players):
        """Valide les paramètres de la session côté client"""
        errors = []
        
        if not name or len(name.strip()) == 0:
            errors.append("Le nom de la session ne peut pas être vide")
        elif len(name) > 100:
            errors.append("Le nom de la session ne doit pas dépasser 100 caractères")
        
        if not theme_ids or len(theme_ids) == 0:
            errors.append("Vous devez sélectionner au moins un thème")
        
        if difficulty not in ["facile", "moyen", "difficile"]:
            errors.append("La difficulté doit être: facile, moyen ou difficile")
        
        if not isinstance(nb_questions, int) or nb_questions < 10 or nb_questions > 50:
            errors.append("Le nombre de questions doit être entre 10 et 50")
        
        if not isinstance(time_limit, int) or time_limit < 10 or time_limit > 60:
            errors.append("Le temps limite doit être entre 10 et 60 secondes")
        
        if mode not in ["solo", "battle"]:
            errors.append("Le mode doit être: solo ou battle")
        
        if not isinstance(max_players, int) or max_players > 10:
            errors.append("Le nombre maximum de joueurs doit être entre 2 et 10")
        
        return errors
    
    def select_themes_multi(self, themes):
        """Permet de sélectionner plusieurs thèmes"""
        if not themes:
            print("  Aucun thème disponible")
            return []
        
        print("\n" + "-" * 60)
        print("SÉLECTION DES THÈMES (multi-sélection)")
        print("-" * 60)
        print("\nThèmes disponibles:")
        for i, theme in enumerate(themes, 1):
            print(f"  {i}. {theme['name']}")
        
        print("\nEntrez les numéros des thèmes séparés par des virgules ou points-virgules")
        print("Exemple: 1,3,5 ou 1;3;5")
        
        while True:
            try:
                choice = input("\nVotre sélection: ").strip()
                if not choice:
                    print("  Vous devez sélectionner au moins un thème")
                    continue
                
                # Accepter virgule, point-virgule ou espace comme séparateur
                choice_cleaned = choice.replace(';', ',').replace(' ', ',')
                theme_indices = [int(x.strip()) - 1 for x in choice_cleaned.split(',') if x.strip()]
                theme_ids = []
                
                for idx in theme_indices:
                    if 0 <= idx < len(themes):
                        theme_ids.append(themes[idx]['id'])
                    else:
                        print(f"  Le thème {idx + 1} n'existe pas")
                        break
                else:
                    if theme_ids:
                        print(f"\n Thèmes sélectionnés:")
                        for theme_id in theme_ids:
                            theme_name = next((t['name'] for t in themes if t['id'] == theme_id), 'Inconnu')
                            print(f"   - {theme_name}")
                        
                        # Vider le buffer stdin avant de continuer
                        sys.stdin.flush()
                        return theme_ids
            except ValueError:
                print("  Veuillez entrer des nombres valides séparés par des virgules ou points-virgules")
    
    def select_option(self, title, options, default_idx=0):
        """Permet de sélectionner une option parmi plusieurs"""
        
        for i, option in enumerate(options, 1):
            marker = "→" if i - 1 == default_idx else " "
            print(f"  {marker} {i}. {option}")
        
        while True:
            try:
                choice = input("\nVotre choix (appuyez sur Entrée pour défaut): ").strip()
                if not choice:
                    return default_idx
                
                idx = int(choice) - 1
                if 0 <= idx < len(options):
                    return idx
                else:
                    print(f"  Veuillez entrer un nombre entre 1 et {len(options)}")
            except ValueError:
                print("  Veuillez entrer un nombre valide")
    
    def input_integer(self, prompt, min_val, max_val, default=None):
        """Demande un entier avec validation"""
        while True:
            try:
                value = input(prompt).strip()
                if not value and default is not None:
                    return default
                
                num = int(value)
                if min_val <= num <= max_val:
                    return num
                else:
                    print(f"  Veuillez entrer un nombre entre {min_val} et {max_val}")
            except ValueError:
                print(f"  Veuillez entrer un nombre valide entre {min_val} et {max_val}")
    
    def create_session_form(self):
        """Formulaire complet de création de session"""
        print("\n" + "=" * 60)
        print("CRÉER UNE NOUVELLE SESSION")
        print("=" * 60)
        
        # 1. Nom de la session
        print("\n" + "-" * 60)
        print("  NOM DE LA SESSION")
        print("-" * 60)
        session_name = input("Entrez le nom de la session: ").strip()
        if not session_name:
            session_name = "Session de Quiz"
        
        # 2. Sélection des thèmes
        print("\n" + "-" * 60)
        print("  SÉLECTION DES THÈMES")
        print("-" * 60)
        themes = self.get_themes()
        theme_ids = self.select_themes_multi(themes)
        
        if not theme_ids:
            print("  Aucun thème sélectionné. Création annulée.")
            return False
        
        # 3. Sélection de la difficulté
        print("\n" + "-" * 60)
        print("  SÉLECTION DE LA DIFFICULTÉ")
        print("-" * 60)
        difficulties = ["Facile", "Moyen", "Difficile"]
        difficulty_idx = self.select_option("Choisissez la difficulté:", difficulties, default_idx=1)
        difficulty = ["facile", "moyen", "difficile"][difficulty_idx]
        
        # 4. Nombre de questions
        print("\n" + "-" * 60)
        print("  NOMBRE DE QUESTIONS")
        print("-" * 60)
        nb_questions = self.input_integer(
            "Nombre de questions (10-50) [défaut: 20]: ",
            10, 50, default=20
        )
        
        # 5. Temps limite
        print("\n" + "-" * 60)
        print("  TEMPS LIMITE PAR QUESTION")
        print("-" * 60)
        time_limit = self.input_integer(
            "Temps en secondes (10-60) [défaut: 30]: ",
            10, 60, default=30
        )
        
        # 6. Mode de jeu
        print("\n" + "-" * 60)
        print("  MODE DE JEU")
        print("-" * 60)
        modes = ["Solo", "Battle"]
        mode_idx = self.select_option("Choisissez le mode de jeu:", modes, default_idx=0)
        mode = ["solo", "battle"][mode_idx]
        
        # 7. Nombre de joueurs (si multijoueur)
        max_players = 1
        if mode == "battle":
            print("\n" + "-" * 60)
            print("  NOMBRE DE JOUEURS")
            print("-" * 60)
            max_players = self.input_integer(
                "Nombre maximum de joueurs (2-10) [défaut: 4]: ",
                2, 10, default=4
            )
        
        # Récapitulatif
        print("\n" + "=" * 60)
        print("RÉCAPITULATIF")
        print("=" * 60)
        print(f"  Nom: {session_name}")
        print(f"  Thèmes: {len(theme_ids)} thème(s) sélectionné(s)")
        print(f"  Difficulté: {difficulty.capitalize()}")
        print(f"  Questions: {nb_questions}")
        print(f"  Temps: {time_limit}s par question")
        print(f"  Mode: {mode.capitalize()}")
        if mode == "battle":
            print(f"  Joueurs: {max_players} max")
        
        confirm = input("\nConfirmer la création? [O/n]: ").strip().lower()
        if confirm and confirm != 'o':
            print("  Création annulée")
            return False
        
        # Validation des paramètres
        errors = self.validate_session_params(
            session_name, theme_ids, difficulty,
            nb_questions, time_limit, mode, max_players
        )
        
        if errors:
            print("\n Erreurs de validation:")
            for error in errors:
                print(f"   - {error}")
            return False
        
        # Création de la session
        data = {
            "name": session_name,
            "themeIds": theme_ids,
            "difficulty": difficulty,
            "nbQuestions": nb_questions,
            "timeLimit": time_limit,
            "mode": mode,
            "maxPlayers": max_players
        }
        
        print("\nCréation de la session...")
        response = self.network.send_request("POST session/create", data)
        
        if response:
            if response.get("statut") == "201":
                self.session_id = response.get("sessionId")
                self.is_session_creator = True
                
                print(f"\n SESSION CRÉÉE AVEC SUCCÈS!")
                print("=" * 60)
                print(f"   ID: {self.session_id}")
                print(f"   Nom: {session_name}")
                print(f"   Mode: {mode.upper()}")
                
                if mode == "battle":
                    print(f"  Vies initiales: {response.get('lives', 4)}")
                
                jokers = response.get('jokers', {})
                print(f"Jokers disponibles:")
                print(f"- 50/50: {jokers.get('fifty', 1)}")
                print(f"- Skip: {jokers.get('skip', 1)}")
                
                print("\nEn attente des autres joueurs...")
                print("=" * 60 + "\n")
                return True
            else:
                print(f"\nErreur: {response.get('message', 'Erreur inconnue')}")
                return False
        
        print("\nErreur: Pas de réponse du serveur")
        return False
    
    def join_session(self):
        """Rejoint une session existante"""
        print("\n" + "=" * 60)
        print("REJOINDRE UNE SESSION")
        print("=" * 60)
        
        sessions = self.get_sessions_list()
        if not sessions:
            print("\nIl n'y a aucune session disponible pour le moment.")
            return False
        
        print("\nSessions disponibles:")
        for i, session in enumerate(sessions, 1):
            print(f"\n{i}. {session['name']}")
            print(f"   Mode: {session['mode']} | Difficulté: {session['difficulty']}")
            print(f"   Joueurs: {session['nbPlayers']}/{session['maxPlayers']} | Questions: {session['nbQuestions']}")
        
        try:
            choice = int(input("\nSélectionnez une session (numéro): ")) - 1
            if 0 <= choice < len(sessions):
                selected_session = sessions[choice]
                session_id = selected_session['id']
                
                data = {"sessionId": session_id}
                response = self.network.send_request("POST session/join", data)
                
                if response:
                    if response.get("statut") == "201":
                        self.session_id = session_id
                        self.is_session_creator = response.get("isCreator", False)
                        print(f"\n Vous avez rejoint la session!")
                        print(f"   Mode: {response.get('mode')}")
                        print(f"   Joueurs: {', '.join(response.get('players', []))}")
                        if response.get('mode') == "battle":
                            print(f"   Vies: {response.get('lives', 4)}")
                        return True
                    else:
                        print(f" Erreur: {response.get('message', 'Erreur inconnue')}")
            else:
                print("  Numéro invalide")
        except ValueError:
            print("  Entrée invalide")
        
        return False
    
    def view_sessions(self):
        """Affiche la liste des sessions disponibles"""
        print("\n" + "=" * 60)
        print("SESSIONS DISPONIBLES")
        print("=" * 60)
        
        sessions = self.get_sessions_list()
        if not sessions:
            print("\n  Aucune session disponible")
            return
        
        for session in sessions:
            print(f"\n  ID: {session['id']} - {session['name']}")
            print(f"   Mode: {session['mode']} | Difficulté: {session['difficulty']}")
            print(f"   Thèmes: {', '.join(session.get('themeNames', []))}")
            print(f"   Questions: {session['nbQuestions']} | Temps: {session['timeLimit']}s")
            print(f"   Joueurs: {session['nbPlayers']}/{session['maxPlayers']}")
            print(f"   Statut: {session['status']}")
    
    def waiting_room(self, pseudo, game_loop_callback):
        """Salle d'attente avant le début de la partie"""
        print("\n" + "=" * 60)
        print(" SALLE D'ATTENTE")
        print("=" * 60)
        
        # Récupérer infos session
        sessions = self.get_sessions_list()

        current_session = None
        
        for session in sessions:
            if session['id'] == self.session_id:
                current_session = session
                break
        
        if not current_session:
            print(" Erreur: Session introuvable")
            return False
        
        
        # Afficher les paramètres
        print(f"\n Session: {current_session['name']}")
        print(f"   Mode: {current_session['mode'].upper()}")
        print(f"   Difficulté: {current_session['difficulty'].capitalize()}")
        print(f"   Questions: {current_session['nbQuestions']}")
        print(f"   Thèmes: {', '.join(current_session.get('themeNames', []))}")
        self.nb_questions = current_session['nbQuestions']
        print(f"\n {current_session['nbPlayers']}/{current_session['maxPlayers']} joueurs")
        
        # Si créateur
        if self.is_session_creator:
            print("\n Vous êtes le créateur ")
            
            while True:
                sessions = self.get_sessions_list()
                session = next((s for s in sessions if s['id'] == self.session_id), None)
                
                if not session:
                    # Session pas dans la liste  démarrée
                    print("\n La partie a démarré !")
                    return True
                
                nb_players = session['nbPlayers']
                max_players = session['maxPlayers']
                min_players = 2 if session['mode'] == 'battle' else 1

                print(f"\r {nb_players}/{max_players} joueurs prêts ", end="", flush=True)
        
                if nb_players >= min_players:
                    print("\n\n Assez de joueurs !")
                    choice = input("[D]émarrer | [R]afraîchir | [Q]uitter : ").upper()
                    
                    if choice == 'D':
                        print("\n Démarrage...")
                        response = self.network.send_request("POST session/start", 
                                                    {"sessionId": self.session_id})
                        
                        if response and response.get("statut") == "200":
                            print(" Partie démarrée !")
                            game_loop_callback()  # Lance le jeu
                            return False  
                        else:
                            print(f" Erreur: {response.get('message') if response else 'Erreur'}")
                    
                    elif choice == 'Q':
                        return False
                else:
                    time.sleep(1)
        
        # Si joueur normal
        else:
            print("\n En attente que le créateur démarre...")
            print("   (Patientez quelques secondes...)")
            
            # Petite pause pour laisser le serveur se préparer
            time.sleep(2)
            
            print("\n La partie va commencer !")
            game_loop_callback()  
            return False