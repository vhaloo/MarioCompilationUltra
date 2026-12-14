# 0.15.0 · 38 améliorations à essayer

[Guide français](README.md) · [English](../en/README.md) · [Téléchargements publics](https://github.com/vhaloo/MarioCompilationUltra/releases/tag/v0.15.0)

## Un passage difficile à apprivoiser

Dans **Sauvegardes et son → Entraînement**, pose ton départ juste avant une série de sauts. Choisis toi-même une ligne d’arrivée, par exemple le premier bloc après le dernier saut. Arrête le chrono à cet endroit à chaque essai.

1. **Départ libre.** Pose ton repère pendant la partie avec `Ctrl+P`.
2. **Nouvel essai.** Reviens à cet instant avec `Ctrl+R`, sans ouvrir la liste des sauvegardes.
3. **Arrivée manuelle.** Arrête le chrono avec `Ctrl+T`. Le jeu continue.
4. **Chrono de jeu.** Le temps vient des images émulées. Les minutes passées dans le menu ne pénalisent pas l’essai.
5. **Compteur d’essais.** Retrouve ton numéro d’essai dans le menu et sur les grands écrans.
6. **Dernier temps et record.** Compare ta dernière traversée à ton meilleur passage.
7. **Essais avec rembobinage.** Le chrono devient ambre et porte un astérisque. Tu peux finir cet essai sans remplacer ton record.
8. **Départ mobile.** Pose un autre repère pour passer à la difficulté suivante. Le compteur et les temps repartent à zéro.
9. **Sortie libre.** Termine l’entraînement en gardant ta position actuelle.
10. **Mémoire temporaire.** Le départ reste dans la session et n’occupe aucune des neuf cases. Un changement de jeu ou un redémarrage le fait disparaître.

## Retrouver la bonne partie

11. **Aperçus réels.** Chaque sauvegarde valide affiche son image d’origine, même si tu joues maintenant en voxels.
12. **Date locale.** L’heure de modification du fichier permet de distinguer deux passages presque identiques.
13. **Galerie souple.** Une, deux ou trois colonnes selon la largeur disponible et la taille du texte.
14. **Lecture sans chargement.** Parcourir les images préserve la position, le son et l’historique de rembobinage.
15. **Chargement progressif.** La galerie décode au maximum une nouvelle miniature visible par image de menu.
16. **Sauvegarde rapide.** `Ctrl+S` prend la première case libre et indique son numéro.
17. **Aucun écrasement en boucle.** Si les neuf cases sont occupées, la commande rapide s’arrête. Le remplacement manuel reste possible après confirmation.
18. **Retour de secours.** `Ctrl+Z` annule une fois le dernier chargement manuel ou le dernier nouvel essai. L’action est également accessible dans le menu.
19. **Échec récupérable.** Si un chargement échoue, le retour précédent reste disponible.
20. **Fichier endommagé.** Le contrôle de la cartouche, du format et des sommes de contrôle précède l’aperçu. Une miniature invalide désactive le bouton de chargement.
21. **Plusieurs jeux sur la même cartouche.** Les repères et les retours sont rattachés au jeu sélectionné.

## Changer d’avis sans refaire ses réglages

22. **Comparaison instantanée.** Applique une apparence simple puis utilise `Ctrl+B` pour alterner entre les deux rendus.
23. **Retour à la caméra précédente.** L’orientation du volume 3D revient avec son apparence.
24. **Réglages indépendants.** Un changement de langue, de volume ou de commandes survit à la comparaison visuelle.
25. **Comparaison par glissement.** Dans les captures réelles, choisis une vue différente de l’originale puis déplace la séparation entre les deux captures locales.
26. **Curseur de précision.** La barre sous les images permet de choisir la répartition au pourcentage près, y compris au clavier et à la manette.
27. **Aucun exemple fictif.** La comparaison apparaît uniquement lorsque les deux images sont disponibles. Dans une édition publique, capture d’abord ta propre scène.
28. **Commandes regroupées.** En mode simple, la reprise, le volume et la sourdine tiennent sur une seule rangée lorsque la fenêtre est assez large.

## Du poignet au casque

29. **Téléphone et tablette.** Règle la taille des touches directement en mode simple.
30. **Lisibilité tactile.** Ajuste aussi leur opacité sans ouvrir les réglages avancés.
31. **Loupe sur la montre.** Active le gros plan et dézoome sur une carte horizontale en 2D. Le jeu affiche la caméra d’origine à plat dans l’espace libre en haut, si elle tient.
32. **Position sur le parcours.** Un pointeur suit le centre de la caméra à travers la déformation choisie.
33. **Touches dégagées.** Les commandes contournent la loupe, y compris en mode gaucher, et gardent leur place lorsque la couronne tourne.
34. **Trois scènes spatiales.** Essaie l’écran, la table d’arcade et la galerie incurvée. Ces raccourcis gardent le choix de la réalité mixte et le suivi des mains. Le rendu dans le casque reste à vérifier.

## Fluidité et entretien

35. **Démarrage allégé.** La décision de reprendre une partie vient du chargement réel de la cartouche, sans deuxième lecture complète.
36. **Audio inversé.** Le rembobinage réutilise le bloc audio retiré de l’historique et conserve les deux canaux.
37. **Caméra à la demande.** Sur une carte sans place pour un gros plan, le moteur évite d’envoyer sa texture si aucune autre vue n’en a besoin.
38. **Aide multilingue.** Les dix guides et les dix interfaces présentent l’entraînement, le retour de secours et les raccourcis. Le texte de la cartouche conserve sa langue.

> Les captures et les sauvegardes de partie restent locales. Les essais automatisés et leurs limites sont détaillés dans le [rapport de validation](../TEST_REPORT.md).
