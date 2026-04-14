#!/usr/bin/env python3
"""
Generator wykresów dla wyników eksperymentów ATSP
Wymaga: pandas, matplotlib
Instalacja: pip install pandas matplotlib
"""

import pandas as pd
import matplotlib.pyplot as plt
import sys
import os

def plot_times(csv_file='times.csv', output_file='wykres_czasu_bf.png'):
    """
    Generuje wykres czasów wykonania algorytmu BF w zależności od N
    """
    try:
        if not os.path.exists(csv_file):
            print(f"✗ Błąd: Nie znaleziono pliku {csv_file}")
            return False

        df = pd.read_csv(csv_file)
        print(f"✓ Wczytano {len(df)} wierszy z {csv_file}")

        plt.figure(figsize=(10, 7))

        # Konwersja na sekundy dla czytelności
        time_s = df['Time_ms'] / 1000

        plt.plot(df['N'], time_s, marker='o', markersize=10,
                linewidth=2.5, color='#2E86AB', label='Brute-Force')

        # Adnotacje z czasami
        for i, row in df.iterrows():
            t_s = row['Time_ms'] / 1000
            if t_s >= 60:
                time_str = f"{t_s/60:.1f} min"
            elif t_s >= 1:
                time_str = f"{t_s:.1f} s"
            else:
                time_str = f"{row['Time_ms']:.2f} ms"
            plt.annotate(time_str,
                        (row['N'], t_s),
                        textcoords="offset points",
                        xytext=(8, 5),
                        ha='left',
                        fontsize=9)

        plt.title('Czas wykonania algorytmu Brute-Force\nw zależności od rozmiaru problemu (N)',
                 fontsize=14, fontweight='bold')
        plt.xlabel('Rozmiar problemu (N - liczba miast)', fontsize=12)
        plt.ylabel('Czas wykonania [s]', fontsize=12)
        plt.grid(True, linestyle='--', alpha=0.6, which='both')
        plt.xticks(df['N'].unique())
        plt.legend(fontsize=11)

        plt.tight_layout()
        plt.savefig(output_file, dpi=300, bbox_inches='tight')
        print(f"✓ Zapisano wykres BF jako '{output_file}'")
        plt.close()

        return True

    except Exception as e:
        print(f"✗ Błąd podczas generowania wykresu czasów: {e}")
        return False

def plot_error_per_algorithm(csv_file='errors.csv'):
    """
    Generuje osobny wykres błędu względnego dla każdego algorytmu
    """
    try:
        if not os.path.exists(csv_file):
            print(f"✗ Błąd: Nie znaleziono pliku {csv_file}")
            return False

        df = pd.read_csv(csv_file)
        print(f"✓ Wczytano {len(df)} wierszy z {csv_file}")

        styles = {
            'Random': {'color': '#E63946', 'marker': 'o'},
            'NN': {'color': '#457B9D', 'marker': 's'},
            'RNN': {'color': '#2A9D8F', 'marker': '^'}
        }

        for algo in df['Algorithm'].unique():
            subset = df[df['Algorithm'] == algo]
            style = styles.get(algo, {'color': 'black', 'marker': 'o'})

            plt.figure(figsize=(10, 7))

            plt.plot(subset['N'], subset['Error_pct'],
                    marker=style['marker'],
                    markersize=12,
                    linewidth=2.5,
                    color=style['color'],
                    label=algo)

            # Adnotacje
            for _, row in subset.iterrows():
                plt.annotate(f'{row["Error_pct"]:.1f}%',
                           (row['N'], row['Error_pct']),
                           textcoords="offset points",
                           xytext=(8, 0),
                           ha='left',
                           fontsize=10,
                           color=style['color'])

            plt.title(f'Średni błąd względny algorytmu {algo}\nwzględem rozwiązania optymalnego (BF)\n(100 instancji dla każdego N)',
                     fontsize=13, fontweight='bold')
            plt.xlabel('Rozmiar problemu (N - liczba miast)', fontsize=12)
            plt.ylabel('Średni błąd względny [%]', fontsize=12)
            plt.grid(True, linestyle='--', alpha=0.6)
            plt.xticks(subset['N'].unique())
            plt.ylim(bottom=0)
            plt.legend(fontsize=11)

            plt.tight_layout()
            output_file = f'wykres_bledu_{algo.lower()}.png'
            plt.savefig(output_file, dpi=300, bbox_inches='tight')
            print(f"✓ Zapisano wykres {algo} jako '{output_file}'")
            plt.close()

        return True

    except Exception as e:
        print(f"✗ Błąd podczas generowania wykresów błędów: {e}")
        return False

def main():
    print("\n" + "="*55)
    print("  Generator wykresów - Projekt ATSP (PEA)")
    print("="*55 + "\n")

    success_times = plot_times()
    print()
    success_errors = plot_error_per_algorithm()

    print("\n" + "="*55)
    if success_times and success_errors:
        print("✓ Wszystkie wykresy wygenerowane pomyślnie!")
        return 0
    else:
        print("✗ Wystąpiły błędy podczas generowania wykresów")
        return 1

if __name__ == "__main__":
    sys.exit(main())
