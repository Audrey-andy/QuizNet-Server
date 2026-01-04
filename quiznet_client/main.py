#!/usr/bin/env python3
"""
QuizNet Client - Point d'entrée principal
Groupe N: Adjada Obine, Manal El Moundif
"""
import sys
from client import QuizNetClient

def main():
    """Fonction principale"""
    print("=" * 60)
    print(" QUIZNET CLIENT")
    print("=" * 60)
    
    client = QuizNetClient()
    
    while True:
        # MENU DE SÉLECTION SERVEUR
        if not client.connected:
            # Découverte des serveurs
            print("\n" + "=" * 60)
            print(" RECHERCHE DE SERVEURS")
            print("=" * 60)
            
            servers = client.discover_servers()
            
            if not servers:
                print("\n Aucun serveur trouvé.")
                print("   Assurez-vous qu'un serveur QuizNet est lancé sur le réseau.")
                
                retry = input("\n[R]echercher à nouveau | [Q]uitter : ").strip().upper()
                if retry != 'R':
                    print("\n Au revoir!")
                    return
                continue
            
            # Sélection du serveur
            selected = client.select_server()
            if not selected:
                print("\n Au revoir!")
                return
            
            # Connexion TCP
            if not client.connect_to_server():
                print("\n Échec de connexion au serveur. Voulez vous reessayer?")
                retry = input("\n[R]éessayer | [Q]uitter : ").strip().upper()
                if retry != 'R':
                    print("\n Au revoir!")
                    return
                continue
            
            # Authentification
            if not client.authentication_menu():
                # Échec connexion joueur, retour à la sélection serveur
                client.disconnect()
                continue
        
        # MENU PRINCIPAL
        try:
            client.main_menu()   
            # Si l'utilisateur se déconnecte volontairement
            client.disconnect()
            # lui poser la question de se reconnecter 
            reconnect = input("\n Se reconnecter à un serveur ? (o/n): ").strip().lower()
            if reconnect != 'o':
                break
            
        except (ConnectionResetError, ConnectionAbortedError, BrokenPipeError):
            # connexion lost detecte
            print("\n\n" + "=" * 60)
            print(" CONNEXION PERDUE AVEC LE SERVEUR !")
            print("=" * 60)
            print("\n   Le serveur s'est arrêté ou la connexion a été interrompue.")
            print("   Retour au menu de sélection du serveur...")
            
            # Nettoyer la connexion
            client.connected = False
            if client.tcp_socket:
                try:
                    client.tcp_socket.close()
                except:
                    pass
                client.tcp_socket = None
            
            client.pseudo = ""
            client.session_id = None
            
            input("\n[Appuyez sur Entrée pour continuer...]")
            continue
        
        except KeyboardInterrupt:
            print("\n\n  Interruption par l'utilisateur")
            client.disconnect()
            break
        
        except Exception as e:
            print(f"\n Erreur inattendue: {e}")
            print("   Retour au menu de sélection du serveur...")
            client.disconnect()
            
            retry = input("\n[R]éessayer | [Q]uitter : ").strip().upper()
            if retry != 'R':
                break
            continue
    
    print("\n Au revoir!\n")

if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\n\n Au revoir!")
        sys.exit(0)