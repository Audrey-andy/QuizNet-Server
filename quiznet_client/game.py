#!/usr/bin/env python3
"""
QuizNet Client - Module boucle de jeu
Groupe N: Adjada Obine, Manal El Moundif
"""
import json
import time

class GameManager:
    """Gère la boucle principale du jeu et l'interaction avec les questions"""
    
    def __init__(self, network_manager, session_manager):
        self.network = network_manager
        self.session = session_manager
        self.pseudo = None
    
    def set_pseudo(self, pseudo):
        """Définit le pseudo du joueur"""
        self.pseudo = pseudo
    
    def game_loop(self):
        """
        Boucle principale du jeu - Gère le déroulement d'une partie complète
        
        Gère les différents types de messages du serveur:
            - POST session/countdown: Compte à rebours avant démarrage
            - POST question/new: Nouvelle question envoyée
            - POST question/results: Résultats d'une question
            - POST session/finished: Fin de la partie avec classement
            - POST session/player/left: Notification de déconnexion
            - POST session/player/eliminated: Joueur éliminé (mode Battle)
        
        Utilise un buffer persistant pour gérer les messages multiples du serveur
        """
        print("\n" + "=" * 60)
        print(" PARTIE EN COURS")
        print("=" * 60)
        
        # État du joueur
        lives = 4  # En mode battle
        jokers = {"fifty": 1, "skip": 1}
        score = 0
        question_number = 0
        total_questions = getattr(self.session, 'nb_questions', 10)
        
        # Attendre les messages du serveur
        self.network.tcp_socket.settimeout(None)  # Pas de timeout, on attend

        try:
            buffer = ""  
            while True:
                # Lire les nouvelles données
                chunk = self.network.tcp_socket.recv(8192).decode()
                if not chunk:
                    print("\n\n CONNEXION PERDUE AVEC LE SERVEUR !")
                    print("   Le serveur s'est arrêté ou la connexion a été interrompue.")
                    print("   Retour au menu de sélection du serveur...")
                    
                    # Fermer la connexion
                    self.network.tcp_socket.close()
                    self.network.tcp_socket = None
                    break
                
                buffer += chunk


                # Chercher UN message complet
                end_pos = -1

                # Option 1 : Chercher }\n 
                if '}\n' in buffer:
                    end_pos = buffer.find('}\n') + 2
                
                # Option 2 : Chercher } sans \n 
                elif '}' in buffer:
                    # Trouver la position du dernier }
                    last_brace = buffer.rfind('}')
                    # Vérifier qu'on a un JSON potentiellement complet
                    try:
                        
                        first_newline = buffer.find('\n')
                        if first_newline != -1 and first_newline < last_brace:
                            potential_json = buffer[first_newline + 1:last_brace + 1]
                            
                            json.loads(potential_json)
                            
                            end_pos = last_brace + 1
                    except json.JSONDecodeError:
                        pass

                if end_pos == -1:
                    continue

                # Extraire le message complet
                data = buffer[:end_pos].strip()
                buffer = buffer[end_pos:] 

                # Parser le message (format: POST commande\n{JSON})
                lines = data.split('\n', 1)
                command = lines[0] if lines else ""
                json_data = lines[1] if len(lines) > 1 else "{}"

                try:
                    message = json.loads(json_data)
                except:
                    # Gérer les erreurs...
                    if '"statut":"408"' in json_data:
                        print(f"\n  TROP TARD ! Temps écoulé.")
                    elif '"statut":"400"' in json_data or '"statut":"404"' in json_data:
                        print(f"\n  Erreur serveur: {json_data[:100]}")
                    else:
                        print(f"\n Message non parsable: {data[:100]}")
                    continue

                #  === DÉCONNEXION D'UN JOUEUR ===
                if "session/player/left" in command or "player/left" in command:
                    disconnected_pseudo = message.get("pseudo", "Joueur inconnu")
                    reason = message.get("reason", "disconnected")
                    nb_players = message.get("nbPlayers", 0)
                    print(f"Joueur déconnecté: {disconnected_pseudo}, raison: {reason}, restants: {nb_players}")
                    
                    print(f"\n\n{'='*60}")
                    print(f" {disconnected_pseudo} S'EST DÉCONNECTÉ")
                    print(f"{'='*60}")
                    print(f"   Raison: {reason}")
                    print(f"   Joueurs restants: {nb_players}")
                    
                    # Si en partie, continuer
                    if nb_players > 0:
                        print("  La partie continue avec les joueurs restants...")
                    else:
                        print("  Vous êtes le dernier joueur. Fin de partie.")
                        break
                    
                    print(f"{'='*60}\n")
                    continue            
                
                # === NOUVELLE QUESTION ===
                if "question/new" in command or "questionId" in message:
                    question_number += 1
                    question_id = message.get("questionId")
                    
                    print("\n\n" + "=" * 60)
                    print(f" QUESTION {question_number}/{total_questions}")
                    print("=" * 60)
                    
                    # Extraire les données
                    question_text = message.get("question", "")
                    question_type = message.get("type", "qcm")
                    answers = message.get("answers", [])
                    time_limit = message.get("timeLimit", 30)
                    theme = message.get("theme", "")
                    difficulty = message.get("difficulty", "")
                    
                    # Afficher la question
                    print(f"\n Thème: {theme} | Difficulté: {difficulty}")
                    print(f"\n{question_text}\n")
                    
                    # Afficher selon le type
                    user_answer = None
                    
                    if question_type == "qcm":
                        # QCM : 4 réponses
                        print("-" * 60)
                        for i, answer in enumerate(answers, 1):
                            print(f"  {i}. {answer}")
                        print("-" * 60)
                        
                        print(f"\n  Vous avez {time_limit} secondes")
                        print(f" Vies: {lives} | Jokers: 50/50={jokers['fifty']}, Skip={jokers['skip']}")
                        
                        #  BOUCLE DE CHOIX 
                        user_answer = None
                        
                        while user_answer is None:  # Tant qu'on n'a pas de réponse valide
                            print("\nOptions: [1-4] Réponse | [5] Joker 50/50 | [S] Skip")
                            choice = input("\nVotre choix: ").strip().upper()
                            
                            
                            # JOKER 50/50
                            if choice == '5':
                                print("\n Utilisation du joker 50/50...")
                                joker_response = self.network.send_request("POST joker/use", {
                                    "sessionId": self.session.session_id,
                                    "jokerType": "fifty"
                                })
                                
                                if not joker_response or joker_response.get("statut") != "200":
                                    error_msg = joker_response.get("message", "Joker non disponible") if joker_response else "Erreur"
                                    print(f"\n {error_msg}")
                                    continue  # Redemande le choix
                                
                                # Succès
                                if "jokers" in joker_response:
                                    jokers = joker_response["jokers"] 
                                remaining = joker_response.get("remainingAnswers", [])
                                jokers['fifty'] -= 1
                                print(f"\n Joker 50/50 activé !")
                                print("\n" + "-" * 60)
                                for ans in remaining:
                                    idx = ans['index']
                                    text = ans['text']
                                    print(f"  {idx + 1}. {text}")
                                print("-" * 60)
                                
                                # Redemander parmi les réponses restantes
                                while True:
                                    choice = input("\nVotre choix: ").strip()
                                    
                                    if choice in ['1', '2', '3', '4']:
                                        choice_idx = int(choice) - 1
                                        if any(ans['index'] == choice_idx for ans in remaining):
                                            user_answer = choice_idx
                                            break
                                        else:
                                            print(" Ce choix n'est plus disponible !")
                                    else:
                                        print(" Choix invalide (1-4)!")
                            
                            # JOKER SKIP 
                            elif choice == 'S' and jokers['skip'] > 0:
                                print("\n  Question passée")
                                jokers['skip'] -= 1
                                user_answer = -1
                            
                            # RÉPONSE NORMALE 
                            elif choice in ['1', '2', '3', '4']:
                                user_answer = int(choice) - 1
                                
                            
                            else:
                                print(" Choix invalide !")
                        
                        # FIN BOUCLE DE CHOIX 
                    
                    elif question_type == "boolean":
                        # Vrai/Faux
                        print("-" * 60)
                        print("  1. Vrai")
                        print("  2. Faux")
                        print("-" * 60)
                        
                        print(f"\n  Vous avez {time_limit} secondes")
                        print(f" Vies: {lives} | Jokers: Skip={jokers['skip']}")
                        print("\n Options: [1] Vrai | [2] Faux | [S] Skip")
                        
                        choice = input("\nVotre choix: ").strip().upper()
                        
                        if choice == 'S' and jokers['skip'] > 0:
                            print("\n  Question passée")
                            jokers['skip'] -= 1
                            user_answer = -1
                        elif choice in ['1', '2']:
                            user_answer = int(choice) - 1  # 0 = Vrai, 1 = Faux
                    
                    elif question_type == "text":
                        # Texte libre
                        print("-" * 60)
                        print("  Réponse libre (tapez votre réponse)")
                        print("-" * 60)
                        
                        print(f"\n  Vous avez {time_limit} secondes")
                        print(f" Vies: {lives} | Jokers: Skip={jokers['skip']}")
                        print("\nOptions: Votre réponse | [S] Skip")
                        
                        choice = input("\nVotre réponse: ").strip()
                        
                        if choice.upper() == 'S' and jokers['skip'] > 0:
                            print("\n  Question passée")
                            jokers['skip'] -= 1
                            user_answer = -2  #  Code spécial pour Skip
                        else:
                            user_answer = choice
                    
                    
                    # ENVOI DE LA RÉPONSE AU SERVEUR
                    
                    # Construit et envoie la réponse sans utiliser send_request()pour éviter de vider le buffer

                    if user_answer is not None:
                        print("\n Envoi de la réponse...")
                        
                        # Construction du JSON de réponse
                        answer_data = {
                            "sessionId": self.session.session_id,
                            "questionId": question_id,
                        }
                        
                        # Format différent selon le type de question
                        if question_type == "text":
                            if user_answer == -2:  
                                answer_data["answer"] = -2
                            else:
                                answer_data["textAnswer"] = user_answer
                        else:
                            answer_data["answer"] = user_answer  # quand c'est QCM ou Boolean
                        
                        # Envoi direct sans vider le buffer pour ne pas perdre les messages
                        message = "POST answer/submit\n" + json.dumps(answer_data, ensure_ascii=False, separators=(',', ':'))
                        self.network.tcp_socket.send(message.encode())
                        print(" Réponse envoyée ! En attente des résultats...")

                        continue  # Retourne dans la boucle pour recevoir les messages suivants                   
                    continue
                
                # ANSWERS TO THE QUESTION
                if "results" in command or "results" in message or "correctAnswer" in message:
                    print("\n" + "=" * 60)
                    print(" RÉSULTATS")
                    print("=" * 60)
                    
                    correct_answer_text = message.get("correctAnswerText", "")
                    explanation = message.get("explanation", "")
                    
                    # Trouver LES résultats dans le tableau
                    results = message.get("results", [])
                    my_result = None
                    for r in results:
                        if r.get("pseudo") == self.pseudo:
                            my_result = r
                            break
                    
                    if my_result:
                        correct = my_result.get("correct", False)
                        points_earned = my_result.get("points", 0)
                        score = my_result.get("totalScore", 0)
                        if "lives" in my_result:  # Seulement en mode Battle
                            lives = my_result.get("lives")
                        
                        # Affichage
                        print(f"\n Score: {score} points", end="")
                        if lives > 0 and lives < 100:  
                            print(f" | Vies: {lives}", end="")
                        print()

                        eliminated = my_result.get("eliminated", False)
                        
                        if correct:
                            print(f"\n CORRECT ! +{points_earned} points")
                        else:
                            print(f"\n FAUX !")
                            if correct_answer_text:
                                print(f"   Bonne réponse: {correct_answer_text}")
                        
                        if explanation:
                            print(f" {explanation}")
                        
                        print(f"\n Score: {score} points |  Vies: {lives}")
                        
                        if eliminated:
                            print("\n VOUS ÊTES ÉLIMINÉ !")
                    
                    # Afficher le classement
                    if results:
                        print("\n CLASSEMENT:")
                        sorted_results = sorted(results, key=lambda x: x.get("totalScore", 0), reverse=True)
                        for i, player in enumerate(sorted_results, 1):
                            emoji = "OH" if player.get("eliminated") else "OK"
                            score_display = player.get('totalScore', player.get('score', 0))
                            print(f"   {i}. {emoji} {player['pseudo']}: {score_display} pts")
                    
                    print("\n  Question suivante dans 5 secondes...")
                    time.sleep(5)
                    continue
                #  CHANGEMENT DE CRÉATEUR 
                elif "creator/changed" in command:
                    old_creator = message.get("oldCreator", "")
                    new_creator = message.get("newCreator", "")
                    
                    print(f"\n {old_creator} s'est déconnecté")
                    print(f"   Nouveau créateur: {new_creator}")
                    
                    # Si c'est moi le nouveau créateur
                    if new_creator == self.pseudo:
                        print("   Vous êtes maintenant le créateur !")
                        print("   Vous pouvez démarrer la partie")
                        self.session.is_session_creator = True                   
                    continue
                
                # FIN DE PARTIE
                if "interrupted" in command:
                    print("\n\n" + "="*60)
                    print("  SESSION INTERROMPUE")
                    print("="*60)
                    reason = message.get('reason', '')
                    msg = message.get('message', 'Session interrompue')
                    print(f"\n  {msg}\n")
                    print("="*60)
                    # Continuer pour recevoir le classement final
                    #continue
                if "session/finished" in command or "winner" in message:                   
                    print(message) 
                    print("PARTIE TERMINÉE !")
                    
                    
                    winner = message.get("winner", "")
                    final_ranking = message.get("ranking", [])
                    mode = message.get("mode", "solo")
                    
                    # Bannière du vainqueur
                    if winner:
                        print(f"VAINQUEUR : {winner.upper()}     ".center(70))
                    
                    # Classement final avec médailles
                    
                    print(" CLASSEMENT FINAL".center(70))
                    print()
                    
                    for i, player in enumerate(final_ranking, 1):
                        # Médailles 
                        if i == 1:
                            medal = "1er"
                            prefix = "| "
                        elif i == 2:
                            medal = "2e"
                            prefix = "| "
                        elif i == 3:
                            medal = "3e"
                            prefix = "| "
                        else:
                            medal = f"{i}."
                            prefix = "|    "
                        
                        # Statut (éliminé ou non)
                        status = "Oups" if player.get("eliminated", False) else "OK"
                        
                        # Score et stats
                        pseudo = player['pseudo']
                        score = player.get('score', 0)
                        correct = player.get('correctAnswers', 0)
                        
                        # Ligne du joueur
                        print(f"{prefix}{medal} {status} {pseudo:.<20} {score:>4} pts ({correct}/{total_questions} corrects)")
                    
                    
                    # Statistiques personnelles détaillées
                    my_stats = None
                    my_rank = 0
                    for i, player in enumerate(final_ranking, 1):
                        if player['pseudo'] == self.pseudo:
                            my_stats = player
                            my_rank = i
                            break
                    
                    if my_stats:
                        print(" VOS STATISTIQUES".center(70))                        
                        print()
                        
                        # Ligne 1: Position et score
                        if my_rank == 1:
                            rank_text = " 1er"
                        elif my_rank == 2:
                            rank_text = " 2ème"
                        elif my_rank == 3:
                            rank_text = " 3ème"
                        else:
                            rank_text = f"   {my_rank}ème"
                        
                        print(f"  Position finale     : {rank_text}")
                        print(f"  Score final         : {my_stats.get('score', 0)} points")
                        print()
                        
                        # Ligne 2: Performance
                        correct_count = my_stats.get('correctAnswers', 0)
                        incorrect_count = total_questions - correct_count
                        accuracy = (correct_count / total_questions * 100) if total_questions > 0 else 0
                        
                        print(f"  Questions réussies  : {correct_count}/{total_questions} ({accuracy:.0f}%)")
                        print(f"  Questions échouées  : {incorrect_count}")
                        print()
                        
                        # Ligne 3: Temps
                        if 'averageTime' in my_stats:
                            avg_time = my_stats['averageTime']
                            print(f"  Temps moyen         : {avg_time:.1f}s par question")
                            print()
                        
                        # Ligne 4: Mode Battle
                        if mode == "battle":
                            lives_left = my_stats.get('lives', 0)
                            eliminated_at = my_stats.get('eliminatedAt', 0)
                            
                            if eliminated_at > 0:
                                print(f"  Éliminé à la question {eliminated_at}")
                            elif lives_left > 0:
                                print(f"  Vies restantes    : {lives_left}/4")
                            print()
                        
                        # Message de félicitations/encouragement
                        if my_rank == 1:
                            print("FÉLICITATIONS ! Vous êtes le champion ! ")
                        elif accuracy >= 80:
                            print("Excellente performance ! Continuez comme ça ! ")
                        elif accuracy >= 60:
                            print("Bon travail ! Vous progressez bien ! ")
                        else:
                            print("Continuez à vous entraîner, vous allez y arriver ! ")                        
                                        
                    input("\n[Appuyez sur Entrée pour retourner au menu principal...]")
                    print("\n Merci. À bientôt sur QuizNet ! \n")
                    break
        
        except KeyboardInterrupt:
            print("\n\n  Partie interrompue par l'utilisateur")
            print("   Retour au menu...")
        except ConnectionResetError:
            print("\n\n CONNEXION PERDUE !")
            print("   Le serveur ne répond plus.")
            print("   Retour au menu de sélection du serveur...")
            self.network.tcp_socket.close()
            self.network.tcp_socket = None
        except Exception as e:
            print(f"\n Erreur de connexion: {e}")
            print("   Retour au menu...")
            self.network.tcp_socket.close()
            self.network.tcp_socket = None
        finally:
            # Nettoyer la session
            self.session.session_id = None
            self.session.is_session_creator = False