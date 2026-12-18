#include <Arduino.h>
#include <Servo.h>

// ---------- Matériel ----------
Servo porteEntree;
Servo porteSortie;

const int trigEntree = 2;
const int echoEntree = 3;
// Capteur de sortie : capteur de PROXIMITE (pas ultrason).
// Sortie numérique du capteur : HIGH par défaut (rien détecté), LOW quand il détecte.
const int capteurSortie = 4;
const int ledEntree  = 6;
const int ledSortie  = 7;
const int buzzer     = 8;

const int PIN_SERVO_ENTREE = 9;
const int PIN_SERVO_SORTIE = 10;

// Boutons de test : permettent de simuler une détection si les capteurs
// ultrason ne sont pas encore branchés (ou pour déboguer rapidement).
const int boutonEntree = 11;
const int boutonSortie = 12;

const int distanceSeuil = 15;   // cm

// ---------- Réglages temporels (non-bloquants) ----------
const unsigned long DUREE_BIP         = 300;   // durée du bip d'alerte
const unsigned long DUREE_PORTE_OUV   = 5000;  // temps porte ouverte pour laisser passer
const unsigned long DELAI_ANTI_REBOND = 500;   // anti-rebond capteur (évite les fausses détections)
const unsigned long DELAI_DEBOUNCE_BTN = 50;   // anti-rebond boutons (mécanique)

// ---------- Machine à états du sas ----------
enum EtatSas {
  ATTENTE,              // sas libre, en attente d'un utilisateur
  OUVERTURE_ENTREE,     // bip puis ouverture de la porte d'entrée
  ENTREE_OUVERTE,       // porte d'entrée ouverte, on laisse le temps de passer
  FERMETURE_ENTREE,     // porte d'entrée qui se referme
  SAS_OCCUPE,           // utilisateur à l'intérieur (fait ses opérations)
  OUVERTURE_SORTIE,     // bip puis ouverture de la porte de sortie
  SORTIE_OUVERTE,       // porte de sortie ouverte
  FERMETURE_SORTIE      // porte de sortie qui se referme
};

EtatSas etat = ATTENTE;
unsigned long tEtat = 0; // horodatage du dernier changement d'état

// ---------- Etat pour l'anti-rebond des boutons ----------
// Pour chaque bouton on garde : la dernière lecture brute, l'état stable
// confirmé, et l'horodatage du dernier changement de lecture brute.
struct Bouton {
  int pin;
  int dernierEtatBrut;
  int etatStable;
  unsigned long tDernierChangement;
};

Bouton btnEntree = { boutonEntree, HIGH, HIGH, 0 };
Bouton btnSortie = { boutonSortie, HIGH, HIGH, 0 };

// ---------- Fonctions utilitaires ----------

long mesurerDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duree = pulseIn(echoPin, HIGH, 30000); // timeout 30ms, non bloquant longtemps
  if (duree == 0) return -1; // pas d'écho = rien détecté / hors de portée

  return duree * 0.034 / 2;
}

bool presenceDetectee(long distance) {
  return (distance > 0 && distance <= distanceSeuil);
}

// Capteur de proximité de sortie : logique inversée par rapport à l'ultrason.
// HIGH = rien détecté (état par défaut), LOW = objet/personne détecté.
bool presenceDetecteeProximite(int pin) {
  return digitalRead(pin) == LOW;
}

// Lecture d'un bouton avec anti-rebond logiciel (bouton câblé en INPUT_PULLUP,
// donc appuyé = LOW). Retourne true UNE SEULE FOIS au moment où l'appui
// est confirmé (front descendant stable), pas en continu tant qu'il est
// maintenu enfoncé.
bool boutonAppuyeConfirme(Bouton &b, unsigned long maintenant) {
  int lecture = digitalRead(b.pin);

  if (lecture != b.dernierEtatBrut) {
    // La lecture vient de changer : on redémarre le chrono anti-rebond
    b.tDernierChangement = maintenant;
    b.dernierEtatBrut = lecture;
  }

  bool appuiConfirme = false;

  if ((maintenant - b.tDernierChangement) >= DELAI_DEBOUNCE_BTN) {
    // La lecture est stable depuis assez longtemps : on l'accepte
    if (lecture != b.etatStable) {
      b.etatStable = lecture;
      if (b.etatStable == LOW) {
        appuiConfirme = true; // front descendant confirmé = appui reel
      }
    }
  }

  return appuiConfirme;
}

void changerEtat(EtatSas nouvelEtat) {
  etat = nouvelEtat;
  tEtat = millis();
}

// ---------- Setup ----------

void setup() {
  porteEntree.attach(PIN_SERVO_ENTREE);
  porteSortie.attach(PIN_SERVO_SORTIE);

  pinMode(trigEntree, OUTPUT);
  pinMode(echoEntree, INPUT);
  pinMode(capteurSortie, INPUT); // le module pilote lui-même sa sortie (HIGH/LOW), pas de pull-up nécessaire
  pinMode(ledEntree, OUTPUT);
  pinMode(ledSortie, OUTPUT);
  pinMode(buzzer, OUTPUT);

  // INPUT_PULLUP : pas besoin de résistance externe.
  // Bouton câblé entre la pin et la masse (GND) -> appuyé = LOW.
  pinMode(boutonEntree, INPUT_PULLUP);
  pinMode(boutonSortie, INPUT_PULLUP);

  porteEntree.write(0);
  porteSortie.write(0);

  Serial.begin(9600);
  Serial.println("Systeme sas initialise. Etat: ATTENTE");
}

// ---------- Boucle principale ----------

void loop() {
  unsigned long maintenant = millis();

  // On mesure en continu (utile pour debug / anti-rebond),
  // mais on ne s'en sert que dans les états où c'est pertinent.
  long distEntree = mesurerDistance(trigEntree, echoEntree);
  bool proxSortie = presenceDetecteeProximite(capteurSortie);

  // Lecture debouncée des boutons de test.
  // IMPORTANT : on appelle ces fonctions à CHAQUE tour de boucle (jamais
  // seulement dans un case précis), sinon le chrono anti-rebond ne serait
  // pas mis à jour correctement quand on change d'état.
  bool appuiEntree = boutonAppuyeConfirme(btnEntree, maintenant);
  bool appuiSortie = boutonAppuyeConfirme(btnSortie, maintenant);

  switch (etat) {

    case ATTENTE:
      // Sécurité : on ne regarde le capteur/bouton d'entrée QUE si le sas est libre.
      // La maquette ne compte pas les personnes.
      if (presenceDetectee(distEntree) || appuiEntree) {
        Serial.println("Utilisateur detecte a l'entree");
        digitalWrite(ledEntree, HIGH);
        tone(buzzer, 1000);
        changerEtat(OUVERTURE_ENTREE);
      }
      break;

    case OUVERTURE_ENTREE:
      // On laisse le bip sonner un court instant avant d'ouvrir
      if (maintenant - tEtat >= DUREE_BIP) {
        noTone(buzzer);
        porteEntree.write(90);
        Serial.println("Porte entree ouverte");
        changerEtat(ENTREE_OUVERTE);
      }
      break;

    case ENTREE_OUVERTE:
      // Porte ouverte pendant la durée définie pour laisser passer la personne
      if (maintenant - tEtat >= DUREE_PORTE_OUV) {
        porteEntree.write(0);
        Serial.println("Porte entree fermee");
        digitalWrite(ledEntree, LOW);
        changerEtat(FERMETURE_ENTREE);
      }
      break;

    case FERMETURE_ENTREE:
      // Petit délai anti-rebond avant de considérer le sas occupé
      if (maintenant - tEtat >= DELAI_ANTI_REBOND) {
        Serial.println("Sas occupe : utilisateur en train d'effectuer ses operations");
        changerEtat(SAS_OCCUPE);
      }
      break;

    case SAS_OCCUPE:
      // Ici, la porte d'entree reste verrouillee (etat non gere = capteur entree ignore).
      // On surveille uniquement le capteur de sortie pour savoir quand
      // l'utilisateur a fini et veut sortir.
      if (proxSortie || appuiSortie) {
        Serial.println("Utilisateur pret a sortir");
        digitalWrite(ledSortie, HIGH);
        tone(buzzer, 1000);
        changerEtat(OUVERTURE_SORTIE);
      }
      break;

    case OUVERTURE_SORTIE:
      if (maintenant - tEtat >= DUREE_BIP) {
        noTone(buzzer);
        porteSortie.write(90);
        Serial.println("Porte sortie ouverte");
        changerEtat(SORTIE_OUVERTE);
      }
      break;

    case SORTIE_OUVERTE:
      if (maintenant - tEtat >= DUREE_PORTE_OUV) {
        porteSortie.write(0);
        Serial.println("Porte sortie fermee");
        digitalWrite(ledSortie, LOW);
        changerEtat(FERMETURE_SORTIE);
      }
      break;

    case FERMETURE_SORTIE:
      if (maintenant - tEtat >= DELAI_ANTI_REBOND) {
        Serial.println("Sas libre. Etat: ATTENTE");
        changerEtat(ATTENTE);
      }
      break;
  }
}
