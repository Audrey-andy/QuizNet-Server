#!/usr/bin/env python3
"""
Fonctions utilitaires QuizNet Client
Groupe N: Adjada Obine, Manal El Moundif
"""
import time

def countdown_timer(seconds):
    """
    Affiche un compte à rebours dans le terminal
    Args: Nombre de secondes à décompter
    Afficher le timer sur la même ligne pour une animation fluide
    """
    for i in range(seconds, 0, -1):
        print(f"\r  Temps restant: {i}s  ", end="", flush=True)
        time.sleep(1)
    print("\r  TEMPS ÉCOULÉ ! ")