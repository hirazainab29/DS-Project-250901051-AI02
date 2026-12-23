"""Creates 100,000 synthetic emergency records (same file every run, seed=42)."""
import csv, os, random

random.seed(42)
FIRST = ["Ali", "Ahmed", "Sara", "Ayesha", "Bilal", "Hina", "Usman", "Fatima", "Hamza", "Zainab"]
LAST = ["Khan", "Shah", "Malik", "Iqbal", "Raza", "Afridi", "Yousaf", "Butt"]
DEPTS = ["Cardiology", "Trauma", "Neurology", "Pediatrics", "Orthopedics", "General"]
BEDS = ["Waiting", "BedAssigned", "ICUHold"]

os.makedirs("data", exist_ok=True)
with open("data/patients.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["id", "name", "severity", "arrival", "department", "bed"])
    arrival = 1_780_000_000
    for pid in range(1, 100_001):
        arrival += random.randint(1, 60)
        severity = random.choices([1, 2, 3, 4, 5], weights=[5, 15, 35, 30, 15])[0]
        w.writerow([pid, f"{random.choice(FIRST)} {random.choice(LAST)}", severity,
                    arrival, random.choice(DEPTS), random.choice(BEDS)])
print("Created data/patients.csv with 100,000 records")
