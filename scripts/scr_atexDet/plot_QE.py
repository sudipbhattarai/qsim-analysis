import matplotlib.pyplot as plt
import pandas as pd

# Read CSV
data = pd.read_csv("./data/inputs/R2496_QE_gemini.csv")
data = pd.read_csv("~/Downloads/plot-data.csv")

# Extract columns
wavelength = data["wl"]
qe = data["qe"]
# crs = data["crs"]

# Create plot
plt.figure(figsize=(5, 6.5))

# Plot QE (dashed)
plt.plot(wavelength, qe, linestyle="--", label="Quantum Efficiency (%)")

# Plot CRS (solid)
# plt.plot(wavelength, crs, linestyle="-", label="Cathode Radiant Sensitivity (mA/W)")

# Log scale for Y-axis
plt.yscale("log")
plt.ylim(0.01, 100)
plt.xlim(100, 800)

# Labels and title
plt.xlabel("Wavelength (nm)")
plt.ylabel("QE (%)")
plt.title("PMT Quantum Efficiency")

# Grid and legend
plt.grid(True, which="both")
plt.legend()

# Show plot
plt.show()
