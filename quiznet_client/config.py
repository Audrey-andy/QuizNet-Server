#!/usr/bin/env python3
"""
Configuration réseau QuizNet Client
Groupe N: Adjada Obine, Manal El Moundif  
"""

# CONFIGURATION RÉSEAU
UDP_PORT = 5555  # Port listen des serveurs via broadcast
UDP_BROADCAST_MESSAGE = "looking for quiznet servers"  
TIMEOUT_UDP = 3  # Durée d'écoute pour decouverte serveur