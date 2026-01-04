#!/usr/bin/env python3
"""
QuizNet Client - Classe principale (orchestration)
Groupe N: Adjada Obine, Manal El Moundif
"""
import sys

from network import NetworkManager
from session import SessionManager
from game import GameManager

class QuizNetClient:
    """
    Client QuizNet - Orchestre les modules réseau, session et jeu
    """
    
    def __init__(self):
        # Initialisation des modules
        self.network = NetworkManager()
        self.session = SessionManager(self.network)
        self.game = GameManager(self.network, self.session)
        
        # État client
        self.pseudo = None
        self.connected = False
    
    # DÉCOUVERTE ET SÉLECTION DES SERVEURS
    
    def discover_servers(self):
        """Découvre les serveurs (délègue au NetworkManager)"""
        return self.network.discover_servers()
    
    def display_servers(self):
        """Affiche la liste des serveurs trouvés"""
        if not self.network.servers:
            print(" Aucun serveur trouvé")
            return False
        
        print("=" * 60)
        print("SERVEURS DISPONIBLES")
        print("=" * 60)
        
        for i, server in enumerate(self.network.servers, 1):
            print(f"\n{i}. {server['name']}")
            print(f"   IP: {server['ip']}")
            print(f"   Port: {server['port']}")
        
        print("\n" + "=" * 60)
        return True
    
    def select_server(self):
        """Permet à l'utilisateur de sélectionner un serveur"""
        if not self.display_servers():
            return None
        
        while True:
            try:
                choice = input("\n Choisir un numéro de serveur ou 'r' pour rechercher à nouveau: ").strip()
                
                if choice.lower() == 'r':
                    self.discover_servers()
                    if not self.display_servers():
                        return None
                    continue
                
                index = int(choice) - 1
                if 0 <= index < len(self.network.servers):
                    self.network.current_server = self.network.servers[index]
                    print(f"\n Serveur choisi: {self.network.current_server['name']}")
                    return self.network.current_server
                else:
                    print(" Numéro invalide")
            except ValueError:
                print(" Entrée invalide")
            except KeyboardInterrupt:
                print("\n\n Au revoir!")
                sys.exit(0)
    
    def connect_to_server(self):
        """Se connecte au serveur TCP (délègue au NetworkManager)"""
        return self.network.connect_to_server()
    
    def disconnect(self):
        """Se déconnecter proprement du serveur"""
        self.network.disconnect()
        self.connected = False
        self.pseudo = ""
        self.session.session_id = None
    
    # AUTHENTIFICATION
    
    def register(self, pseudo, password):
        """Inscrit un nouveau joueur"""
        print(f"\n Inscription de {pseudo}...")
        
        data = {"pseudo": pseudo, "password": password}
        response = self.network.send_request("POST player/register", data)
        
        if response:
            if response.get("statut") == "201":
                print(f"    {response.get('message', 'Inscription réussie')}")
                self.pseudo = pseudo
                self.game.set_pseudo(pseudo)
                return True, response.get('message')
            else:
                error_msg = response.get('message', 'Erreur inconnue')
                print(f"    {error_msg}")
                return False, error_msg
        
        return False, "Pas de réponse du serveur"
    
    def login(self, pseudo, password):
        """Connecte un joueur existant"""
        print(f"\n Connexion de {pseudo}...")
        
        data = {"pseudo": pseudo, "password": password}
        response = self.network.send_request("POST player/login", data)
        
        if response:
            if response.get("statut") == "200":
                print(f"    {response.get('message', 'Connexion réussie')}")
                self.pseudo = pseudo
                self.game.set_pseudo(pseudo)
                return True, response.get('message')
            else:
                error_msg = response.get('message', 'Erreur inconnue')
                print(f"    {error_msg}")
                return False, error_msg
        
        return False, "Pas de réponse du serveur"
    
    def authentication_menu(self):
        """Menu d'authentification"""
        print("\n" + "=" * 60)
        print("AUTHENTIFICATION")
        print("=" * 60)
        
        while True:
            print("\n1. S'inscrire (créer un compte)")
            print("2. Se connecter")
            print("3. Retour (choisir un autre serveur)")
            print("4. Quitter")
            
            choice = input("\n Votre choix: ").strip()
            
            if choice == "1":
                print("\n" + "-" * 60)
                print(" INSCRIPTION")
                print("-" * 60)
                
                pseudo = input("Pseudo: ").strip()
                if not pseudo:
                    print(" Le pseudo ne peut pas être vide")
                    continue
                
                password = input("Password: ").strip()
                if not password:
                    print(" Le password ne peut pas être vide")
                    continue
                
                password_confirm = input("Confirmer le mot de passe: ").strip()
                if password != password_confirm:
                    print(" Vous avez oublié votre mot de passe.")
                    continue
                
                success, message = self.register(pseudo, password)
                
                if success:
                    print("\n Inscription réussie!")
                    print(f" Bienvenue {pseudo}! \n")
                    return True
                else:
                    if "already exists" in message.lower():
                        print("\n Quelqu'un a deja ce pseudo .\n")
            
            elif choice == "2":
                print("\n" + "-" * 60)
                print(" CONNEXION")
                print("-" * 60)
                
                pseudo = input("Pseudo: ").strip()
                password = input("Mot de passe: ").strip()
                
                success, message = self.login(pseudo, password)
                
                if success:
                    print("\n Connexion réussie!")
                    print(f" C'est encore toi. Rebienvenue {pseudo}! \n")
                    return True
                else:
                    if "invalid credentials" in message.lower():
                        print("\n Pseudo ou mot de passe incorrect.\n")
            
            elif choice == "3":
                return False
            
            elif choice == "4":
                print("\n Bah..... Bye!")
                sys.exit(0)
            
            else:
                print(" Choix invalide")
    
    # MENU PRINCIPAL
    
    def main_menu(self):
        """Menu principal après authentification"""
        while True:
            try:
                print("\n" + "=" * 60)
                print(f"MENU PRINCIPAL - Connecté en tant que: {self.pseudo}")
                print("=" * 60)
                print("\n1. Consulter liste des sessions")
                print("2. Créer nouvelle session")
                print("3. Rejoindre session existante")
                print("4. Afficher mes infos")
                print("5. Se déconnecter")
                
                choice = input("\n Votre choix: ").strip()
                
                if choice == "1":
                    self.session.view_sessions()
                
                elif choice == "2":
                    if self.session.create_session_form():
                        print("\n Session prête! (Attente des autres joueurs...)")
                        if self.session.waiting_room(self.pseudo, self.game.game_loop):
                            # Si la salle d'attente retourne True, the game begin
                            print("\n Démarrage de la partie...")
                        else:
                            print("\n  Vous avez quitté la session.")
                        input("Appuyez sur Entrée pour continuer...")
                
                elif choice == "3":
                    if self.session.join_session():
                        print("\n Session rejointe! (En attente du créateur...)")
                        if self.session.waiting_room(self.pseudo, self.game.game_loop):
                            print("\n Démarrage de la partie...")
                        else:
                            print("\n Vous avez quitté la session.")
                        input("Appuyez sur Entrée pour continuer...")
                
                elif choice == "4":
                    print(f"\n" + "=" * 60)
                    print(" MES INFORMATIONS")
                    print("=" * 60)
                    print(f"  Pseudo: {self.pseudo}")
                    print(f"  Serveur: {self.network.current_server['name']}")
                    print(f"  Adresse: {self.network.current_server['ip']}:{self.network.current_server['port']}")
                    print("=" * 60)
                
                elif choice == "5":
                    print("\n À bientôt!")
                    break
                
                else:
                    print(" Choix invalide")
            
            # GESTION DES ERREURS DE CONNEXION
            except (ConnectionResetError, ConnectionAbortedError, BrokenPipeError):
                # L'exception va être remontée à main()
                raise
            
            except KeyboardInterrupt:
                print("\n\n  Interruption par l'utilisateur")
                break
            
            except Exception as e:
                print(f"\n Erreur dans le menu: {e}")
                import traceback
                traceback.print_exc()
                
                retry = input("\n[C]ontinuer | [Q]uitter : ").strip().upper()
                if retry == 'Q':
                    break
