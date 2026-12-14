import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

df = pd.read_csv("ber_bler.csv")

# Нули → NaN, чтобы semilogy не падал в 1e-300
df["BER"]  = df["BER"].replace(0, np.nan)
df["BLER"] = df["BLER"].replace(0, np.nan)

# ==========================================================
# ГРАФИК 1: BER/BLER от SNR
# ==========================================================
fig, axes = plt.subplots(1, 2, figsize=(13, 5))

for N, marker in [(5, "o"), (100, "s")]:
    d = df[df["N"] == N].sort_values("SNR_dB")
    axes[0].semilogy(d["SNR_dB"], d["BER"],  marker=marker, label=f"N={N}")
    axes[1].semilogy(d["SNR_dB"], d["BLER"], marker=marker, label=f"N={N}")

axes[0].set_xlabel("SNR, дБ"); axes[0].set_ylabel("BER")
axes[0].set_title("Bit Error Rate"); axes[0].grid(True, which="both", ls=":")
axes[0].legend()

axes[1].set_xlabel("SNR, дБ"); axes[1].set_ylabel("BLER")
axes[1].set_title("Block Error Rate"); axes[1].grid(True, which="both", ls=":")
axes[1].legend()

plt.tight_layout()
plt.savefig("plots/ber_bler_snr.png", dpi=180)
plt.close(fig)
print("saved plots/ber_bler_snr.png")

# ==========================================================
# ГРАФИК 2: BER/BLER от σ
# ==========================================================
fig, axes = plt.subplots(1, 2, figsize=(13, 5))

for N, mk, color in [(5, "o", "C0"), (100, "s", "C1")]:
    d = df[df["N"] == N].sort_values("sigma")
    x = d["sigma"].values

    axes[0].semilogy(x, d["BER"].values,  marker=mk, color=color,
                     lw=1.5, label=f"N={N}")
    axes[1].semilogy(x, d["BLER"].values, marker=mk, color=color,
                     lw=1.5, label=f"N={N}")

axes[0].set_xlabel("σ (среднеквадратическое отклонение шума)"); axes[0].set_ylabel("BER")
axes[0].set_title("Bit Error Rate vs σ")
axes[0].grid(True, which="both", ls=":"); axes[0].legend()
axes[0].set_xlim(0, 3.1)

axes[1].set_xlabel("σ (Среднеквадратическое отклонение шума)"); axes[1].set_ylabel("BLER")
axes[1].set_title("Block Error Rate vs σ")
axes[1].grid(True, which="both", ls=":"); axes[1].legend()
axes[1].set_xlim(0, 3.1)

plt.tight_layout()
plt.savefig("plots/ber_bler_sigma.png", dpi=180)
plt.close(fig)
print("saved plots/ber_bler_sigma.png")