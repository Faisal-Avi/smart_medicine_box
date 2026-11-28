#ifndef DATATYPES_H
#define DATATYPES_H

#include <Arduino.h>

struct Medicine {
  String medicine_name;
  String dosage;
  String meal_type;
  String alarm_time;
  String duration;
  String end_date;
  bool   triggeredToday;
  bool   isTaken;
};

struct Patient {
  String   patient_name;
  int      age;
  String   gender;
  Medicine medicines[20];
  int      medicineCount;
};

// Shared Global Variables
extern Patient patients[10];
extern int patientCount;
extern int currentPatientIndex;
extern int currentMedicineIndex;

extern bool dataLoaded;
extern bool audioReady;
extern bool audioPlaying;

#endif