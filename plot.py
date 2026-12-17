import argparse
from pathlib import Path

import pandas as pd
import matplotlib.pyplot as plt

plt.rcParams.update({
    "font.size": 18,
    "axes.titlesize": 24,
    "axes.labelsize": 22,
    "xtick.labelsize": 18,
    "ytick.labelsize": 18,
    "legend.fontsize": 18,
    "figure.titlesize": 26,
    "lines.linewidth": 2.5,
    "figure.figsize": (12, 7),
    "mathtext.fontset": "cm",
    "font.family": "serif",
})

# Arguments de la ligne de commande
parser = argparse.ArgumentParser(
    description="Visualisation des données."
)

parser.add_argument(
    "--name",
    default="data.csv",
    help="Nom du fichier CSV (défaut : data.csv)"
)

args = parser.parse_args()

filename = Path(args.name)

if filename.suffix.lower() != ".csv":
    filename = Path(str(filename) + ".csv")

# Chargement des données
df = pd.read_csv(filename)


def plot_data(prefix, title, ylabel, reference=None, scale=1.0):
    fig, ax = plt.subplots(figsize=(10, 6))

    for column in df.columns:
        if column.startswith(prefix):
            species = column[len(prefix):]

            ax.plot(
                df["t"],
                scale*df[column],
                label=species
            )

    if reference is not None:
        ax.axhline(
            reference,
            color="gray",
            linestyle="--",
            linewidth=0.8
        )

    ax.set_title(title)
    ax.set_xlabel("Temps (années)")
    ax.set_ylabel(ylabel)
    if "pollution_jump" in df.columns:
        jumps = df.loc[df["pollution_jump"] == 1, "t"].unique()

        for i, t in enumerate(jumps):
            ax.axvline(
                x=t,
                color="red",
                linestyle="--",
                linewidth=1.5,
                alpha=0.8,
                label="Déversement/Nettoyage" if i == 0 else None
            )
    ax.legend()
    ax.grid(True)

    fig.tight_layout()


# Populations relatives
plot_data(
    "Erel_",
    "Évolution des populations",
    r"$E_i(t)/E_i(0)$",
    reference=1.0
)

# Quantités totales de toxines
plot_data(
    "T_",
    "Accumulation des toxines",
    r"$T_i(t)$"
)

# Charges toxiques individuelles
plot_data(
    "C_",
    "Charge toxique moyenne par individu",
    r"toxines par kg $(\mu g/kg)$",
    scale=5000/0.273145
)

plt.show()
