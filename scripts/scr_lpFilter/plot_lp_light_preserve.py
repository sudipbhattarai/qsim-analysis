# This script plots the PE response and light preservation
# by the long pass filter from different studies

import os

import matplotlib.pyplot as plt
import numpy as np

# -------------------------------------------------
# Output directory
# -------------------------------------------------
sourcedir = os.path.expanduser("~/moller/analysis/qsim-analysis/")
outdir = sourcedir + "/data/outputs/plots/misc"
os.makedirs(outdir, exist_ok=True)

# -------------------------------------------------
# Raw PE data
# -------------------------------------------------
data = {
    "Qsim": {
        "wavelength": np.array([0, 300, 350, 400, 425, 450]),
        "pe": np.array([28.0, 21.0, 18.0, 11.0, 7.0, 5.0]),
    },
    "Testbeam": {
        "wavelength": np.array([0, 350, 400]),
        "pe": np.array([28.0, 18.0, 15.0]),
    },
    "Cosmic": {
        "wavelength": np.array([0, 280, 320, 400, 425, 450]),
        "pe": np.array([5.1, 3.8, 3.4, 2.4, 1.74, 0.98]),
    },
}

# -------------------------------------------------
# Plot 1: Wavelength vs PE
# -------------------------------------------------
plt.figure(figsize=(8, 5))

for label, d in data.items():
    plt.plot(
        d["wavelength"],
        d["pe"],
        marker="o",
        linestyle="",
        label=label,
    )

plt.xlabel("Filter Wavelength (nm)")
plt.ylabel("Photoelectrons (PE)")
plt.title("Filter Wavelength vs Photoelectrons")
plt.legend()
plt.grid(linestyle="--", linewidth=0.5, color="gray")

plt.tight_layout()
plt.savefig(f"{outdir}/lp_wavelength_vs_pe.png")
plt.show()

# -------------------------------------------------
# Plot 2: Wavelength vs Light Preservation (%)
# -------------------------------------------------
plt.figure(figsize=(8, 5))

for label, d in data.items():
    wavelength = d["wavelength"]
    pe = d["pe"]

    # Reference PE at 0 nm (no filter)
    pe_ref = pe[wavelength == 0][0]

    # Light preservation (%)
    light_preserved = (pe / pe_ref) * 100.0

    plt.plot(
        wavelength,
        light_preserved,
        marker="o",
        linestyle="",
        label=label,
    )

plt.xlabel("Filter Wavelength (nm)")
plt.ylabel("Light Preserved (%)")
plt.title("Filter Wavelength vs Light Preservation")
plt.legend()
plt.grid(linestyle="--", linewidth=0.5, color="gray")
plt.ylim(0, 110)

plt.tight_layout()
plt.savefig(f"{outdir}/lp_light_preserve.png")
plt.show()
