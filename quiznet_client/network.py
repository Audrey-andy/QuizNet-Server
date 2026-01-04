#!/usr/bin/env python3
"""
QuizNet Client - Module réseau
Groupe N: Adjada Obine, Manal El Moundif
"""
import socket
import json
import time
import platform

from config import *

class NetworkManager:
    """Gère toutes les communications réseau (UDP/TCP)"""
    
    def __init__(self):
        self.servers = []
        self.tcp_socket = None
        self.current_server = None
        self.os_type = platform.system()
    
    def discover_servers(self):
        """
        Découvre les serveurs QuizNet disponibles sur le réseau local via UDP broadcast
        
        Processus:
            1. Envoie un message broadcast UDP sur le port 5555
            2. Si broadcast bloqué, scan automatique du sous-réseau local
            3. Écoute les réponses pendant TIMEOUT_UDP secondes
            4. Parse les réponses au format: "hello i'm a quiznet server:NAME:PORT" OU JSON
            5. Stocke les serveurs uniques dans self.servers
        
        Retours: list: Liste des serveurs découverts [{name, ip, port}, ...]
        """
        print("\n Recherche de serveurs QuizNet...")
        print(f" Broadcast UDP sur port {UDP_PORT}...")
        
        self.servers = []
        udp_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        
        # Configuration socket compatible Windows/Linux
        try:
            udp_socket.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
            if self.os_type != 'Windows':
                udp_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        except Exception as e:
            print(f"[WARNING] Configuration socket: {e}")
        
        udp_socket.settimeout(0.5)
        
        try:
            # Envoi broadcast classique
            udp_socket.sendto(UDP_BROADCAST_MESSAGE.encode('utf-8'), ('<broadcast>', UDP_PORT))
            print(f"   Broadcast envoyé: '{UDP_BROADCAST_MESSAGE}'")
            
            # Scan du sous-réseau si broadcast bloqué
            try:
                # Obtenir l'IP locale
                temp_sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                temp_sock.connect(("8.8.8.8", 80))
                my_ip = temp_sock.getsockname()[0]
                temp_sock.close()
                
                print(f"IP locale: {my_ip}")
                
                # Détecter le masque de sous-réseau selon l'OS
                netmask = None
                
                if self.os_type == 'Windows':
                    # Windows: utiliser subprocess pour ipconfig
                    import subprocess
                    try:
                        result = subprocess.run(['ipconfig'], capture_output=True, text=True, timeout=2)
                        lines = result.stdout.split('\n')
                        
                        # Chercher la ligne avec notre IP puis le masque
                        found_ip = False
                        for line in lines:
                            if my_ip in line:
                                found_ip = True
                            if found_ip and 'Masque' in line:
                                # Extraire le masque
                                parts = line.split(':')
                                if len(parts) > 1:
                                    netmask = parts[1].strip()
                                    break
                    except:
                        pass
                else:
                    # Linux: utiliser ip addr
                    import subprocess
                    try:
                        result = subprocess.run(['ip', 'addr'], capture_output=True, text=True, timeout=2)
                        lines = result.stdout.split('\n')
                        
                        for line in lines:
                            if my_ip in line and '/' in line:
                                parts = line.split()
                                for part in parts:
                                    if my_ip in part and '/' in part:
                                        cidr = part.split('/')[1]
                                        # Convertir CIDR en masque
                                        cidr_to_mask = {
                                            '8': '255.0.0.0',
                                            '16': '255.255.0.0',
                                            '24': '255.255.255.0',
                                            '28': '255.255.255.240'
                                        }
                                        netmask = cidr_to_mask.get(cidr, '255.255.255.0')
                                        break
                    except:
                        pass
                
                # Par défaut: masque /24
                if not netmask:
                    netmask = '255.255.255.0'
                    print(f"[WARNING] Masque non détecté, utilisation /24 par défaut")
                else:
                    print(f" Masque détecté: {netmask}")
                
                # Calcule du sous-réseau selon le masque
                ip_parts = [int(x) for x in my_ip.split('.')]
                mask_parts = [int(x) for x in netmask.split('.')]
                
                # Calculer l'adresse réseau
                network_parts = [ip_parts[i] & mask_parts[i] for i in range(4)]
                
                # Calcule du broadcast
                broadcast_parts = [network_parts[i] | (255 - mask_parts[i]) for i in range(4)]
                
                network_addr = '.'.join(map(str, network_parts))
                broadcast_addr = '.'.join(map(str, broadcast_parts))
                
                print(f"réseau: {network_addr}")
                print(f" Brodcast: {broadcast_addr}")
                
                # Calcule du nombre d'IPs à scanner
                total_ips = 1
                for i in range(4):
                    total_ips *= (broadcast_parts[i] - network_parts[i] + 1)
                
                print(f"Scan de {total_ips} adresses...")
                
                # Si le réseau est trop grand (>1024 IPs), forcer un scan /24
                if total_ips > 1024:
                    print(f"[WARNING] Réseau trop grand, scan /24 uniquement")
                    subnet = '.'.join(map(str, ip_parts[:3]))
                    
                    for i in range(1, 255):
                        target_ip = f"{subnet}.{i}"
                        try:
                            udp_socket.sendto(UDP_BROADCAST_MESSAGE.encode('utf-8'), (target_ip, UDP_PORT))
                        except:
                            pass
                else:
                    # Scan du sous-réseau complet
                    # Générer toutes les IPs entre network et broadcast
                    for i in range(network_parts[3], broadcast_parts[3] + 1):
                        target_ip = f"{network_parts[0]}.{network_parts[1]}.{network_parts[2]}.{i}"
                        try:
                            udp_socket.sendto(UDP_BROADCAST_MESSAGE.encode('utf-8'), (target_ip, UDP_PORT))
                        except:
                            pass
                            
            except Exception as e:
                print(f"[WARNING] Scan sous-réseau: {e}")
            
            print(f"Ecoute pendant {TIMEOUT_UDP} secondes...\n")
            
            # Réception des réponses
            start_time = time.time()
            while time.time() - start_time < TIMEOUT_UDP:
                try:
                    data, addr = udp_socket.recvfrom(1024)
                    
                    try:
                        response = data.decode('utf-8').strip()
                    except UnicodeDecodeError:
                        try:
                            response = data.decode('latin-1').strip()
                        except:
                            continue
                    
                    server_name = None
                    tcp_port = None
                    server_ip = addr[0]
                    
                    # Parser format JSON
                    if response.startswith('{'):
                        try:
                            json_data = json.loads(response)
                            
                            server_name = json_data.get('server_name') or json_data.get('name')
                            tcp_port = json_data.get('port')
                            
                            json_ip = json_data.get('ip_address') or json_data.get('ip')
                            if json_ip and json_ip not in ["127.0.0.1", "localhost", "0.0.0.0"]:
                                server_ip = json_ip
                            
                        except json.JSONDecodeError as e:
                            print(f"[WARNING] JSON invalide: {e}")
                    
                    # Parser format texte "hello i'm a quiznet server:NAME:PORT"
                    elif response.lower().startswith("hello") and "quiznet server" in response.lower():
                        
                        marker = "quiznet server:"
                        marker_pos = response.lower().find(marker)
                        
                        if marker_pos != -1:
                            after_marker = response[marker_pos + len(marker):].strip()
                            parts = after_marker.split(':')
                            
                            if len(parts) >= 2:
                                port_str = parts[-1].strip()
                                name_parts = parts[:-1]
                                server_name = ':'.join(name_parts).strip()
                                
                                try:
                                    tcp_port = int(port_str)
                                except ValueError:
                                    print(f"[WARNING] Port invalide: {port_str}")
                                    continue
                    
                    # Ajouter le serveur
                    if server_name and tcp_port:
                        server_info = {
                            'name': server_name,
                            'ip': server_ip,
                            'port': tcp_port,
                        }
                        
                        if not any(s['ip'] == server_ip and s['port'] == tcp_port for s in self.servers):
                            self.servers.append(server_info)
                            print(f"Serveur trouvé: {server_name}")
                            print(f"     {server_ip}:{tcp_port}\n")
                                
                except socket.timeout:
                    continue
                except OSError as e:
                    if self.os_type == 'Windows' and hasattr(e, 'winerror') and e.winerror == 10054:
                        continue
                    continue
                except Exception as e:
                    print(f"[WARNING] Erreur réception: {e}")
                    continue
                    
        except Exception as e:
            print(f"Erreur broadcast: {e}")
        finally:
            udp_socket.close()
        
        print(f"{len(self.servers)} serveur(s) trouvé(s)\n")
        return self.servers
    
    def connect_to_server(self, server=None):
        """Se connecte au serveur TCP"""
        if server is None:
            server = self.current_server
        
        if server is None:
            print(" Aucun serveur sélectionné")
            return False
        
        try:
            print(f"\n Connexion à {server['name']}...")
            print(f"   {server['ip']}:{server['port']}")
            
            self.tcp_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            # TODO: Rendre le timeout configurable
            self.tcp_socket.settimeout(10)
            self.tcp_socket.connect((server['ip'], server['port']))
            self.tcp_socket.settimeout(None)
            
            print("Connecté!\n")
            return True
            
        except socket.timeout:
            print(f" Timeout: Le serveur ne répond pas\n")
            self.tcp_socket = None
            return False
        except Exception as e:
            print(f" Erreur de connexion: {e}\n")
            self.tcp_socket = None
            return False
    
    def send_request(self, command, data=None, json_str=None):
        """
        Envoie une requête au serveur et attend la réponse
        Format du protocole:
            COMMANDE
            {JSON_DATA}
        
        Arguments:
            command (str): Commande HTTP-like (ex: "POST player/login")
            data (dict): Dictionnaire à convertir en JSON 
            json_str (str): JSON pré-formaté
        Returns: dict: Réponse du serveur parsée en JSON, ou None en cas d'erreur
        
        Raises: ConnectionError: Si la connexion est perdue
        """
        if not self.tcp_socket:
            print("Non connecté au serveur")
            return None
        
        try:
            # Vider le buffer avant l'envoi pour éviter les messages parasites
            self.tcp_socket.setblocking(False)
            try:
                while True:
                    old_data = self.tcp_socket.recv(4096)
                    if not old_data:
                        break
            except BlockingIOError:
                pass  # Buffer vide - normal
            except (socket.error, OSError) as e:
                # Gestion compatible Windows/Linux des erreurs non-bloquantes
                if self.os_type == 'Windows':
                    # Windows: WSAEWOULDBLOCK (10035)
                    if hasattr(e, 'winerror') and e.winerror == 10035:
                        pass
                    elif hasattr(e, 'errno') and e.errno == 10035:
                        pass
                    else:
                        raise
                else:
                    # Linux: EAGAIN ou EWOULDBLOCK
                    import errno
                    if e.errno not in (errno.EAGAIN, errno.EWOULDBLOCK):
                        raise
            finally:
                self.tcp_socket.setblocking(True)
            
            # Construire le message selon le protocole
            message = command
            if json_str:
                message += "\n" + json_str
            elif data:
                # TODO: Vérifier si separators=(',', ':') est nécessaire
                json_data = json.dumps(data, ensure_ascii=False, separators=(',', ':'))
                message += "\n" + json_data
            
            # Envoi de la requête
            self.tcp_socket.sendall(message.encode('utf-8'))
            
            # Réception de la réponse
            response = self.tcp_socket.recv(8192).decode('utf-8').strip()
            
            if not response:
                raise ConnectionError("Serveur déconnecté")
            
            # Parser le JSON dans la réponse
            json_start = response.find('{')
            if json_start >= 0:
                json_str = response[json_start:]
                json_end = json_str.rfind('}') + 1
                if json_end > 0:
                    json_str = json_str[:json_end]
                    parsed = json.loads(json_str)
                    return parsed
            
            print("[WARNING] Aucun JSON trouvé dans la réponse")
            return None
        
        # Gestion des erreurs de connexion
        except (ConnectionResetError, ConnectionAbortedError, BrokenPipeError) as e:
            print(f"\n CONNEXION PERDUE: Le serveur ne répond plus")
            try:
                self.tcp_socket.close()
            except:
                pass
            self.tcp_socket = None
            raise
        
        except ConnectionError as e:
            print(f"\n ERREUR DE CONNEXION: {e}")
            try:
                self.tcp_socket.close()
            except:
                pass
            self.tcp_socket = None
            raise
        
        except json.JSONDecodeError as e:
            print(f"Erreur parsing JSON: {e}")
            return None
        
        except socket.timeout:
            print("Timeout: Le serveur ne répond pas")
            return None
        
        except Exception as e:
            print(f" Erreur communication: {e}")
            return None
    
    def disconnect(self):
        """Se déconnecter proprement du serveur"""
        if self.tcp_socket:
            try:
                self.tcp_socket.close()
            except:
                pass
        
        self.tcp_socket = None
        print(" Déconnexion réussie")