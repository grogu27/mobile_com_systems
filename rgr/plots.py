import pandas as pd
import matplotlib.pyplot as plt
import os

os.makedirs("plots", exist_ok=True)

df = pd.read_csv("signal.csv")

plt.figure(figsize=(15, 3))
# drawstyle='steps-post' рисует прямоугольные импульсы
plt.plot(df['time'], df['amplitude'], drawstyle='steps-post', color='blue', linewidth=1.5)
plt.title('Baseband Signal (Amplitude Modulation)')
plt.xlabel('Time (Samples)')
plt.ylabel('Amplitude (Bit)')

# Принудительно ставим метки только 0 и 1
plt.yticks([0, 1])
plt.ylim(-0.2, 1.2)

# Добавляем сетку для красоты
plt.grid(True, linestyle='--', alpha=0.7)

plt.tight_layout()
plt.savefig("./plots/signal.png")
# Читаем файл с шумом
df = pd.read_csv("noisy_signal.csv")

plt.figure(figsize=(15, 4))
# Рисуем линию без 'steps-post', так как шум делает сигнал гладким/ломаным
plt.plot(df['time'], df['amplitude'], color='purple', linewidth=1)
plt.title('Received Noisy Signal (with AWGN)')
plt.xlabel('Time (Samples)')
plt.ylabel('Amplitude')

# Ограничиваем ось Y, чтобы было видно форму сигнала, 
# но не улететь в космос из-за выбросов шума
plt.ylim(-2, 3) 
plt.grid(True, linestyle='--', alpha=0.7)

plt.tight_layout()
plt.savefig("./plots/noisy_signal.png")

# Читаем новый файл
df = pd.read_csv("signal_shifted.csv")

plt.figure(figsize=(15, 3))
plt.plot(df['time'], df['amplitude'], drawstyle='steps-post', color='red', linewidth=1.5)
plt.title('Signal with Channel Delay (Shift)')
plt.xlabel('Time (Samples)')
plt.ylabel('Amplitude')

plt.yticks([0, 1])
plt.ylim(-0.2, 1.2)
plt.grid(True, linestyle='--', alpha=0.7)

plt.tight_layout()
plt.savefig("./plots/signal_shifted.png")


# 1. Загрузка данных
def load_signal(filename):
    try:
        df = pd.read_csv(filename)
        return df['amplitude'].values
    except Exception as e:
        print(f"Ошибка загрузки {filename}: {e}")
        return None

sig_short = load_signal("signal_short.csv")    # N/2
sig_medium = load_signal("signal_medium.csv")  # N
sig_long = load_signal("signal_long.csv")      # N*2
sig_noisy = load_signal("noisy_signal.csv")    # Шум

# 2. Функция для вычисления спектра
def compute_spectrum(signal, fs=1000):
    signal = signal - np.mean(signal) # Убираем DC
    fft_result = np.fft.fft(signal)
    fft_magnitude = np.abs(fft_result)
    freqs = np.fft.fftfreq(len(signal), d=1/fs)
    half_len = len(signal) // 2
    return freqs[:half_len], fft_magnitude[:half_len]

fs = 1000

f_short, mag_short = compute_spectrum(sig_short, fs)
f_medium, mag_medium = compute_spectrum(sig_medium, fs)
f_long, mag_long = compute_spectrum(sig_long, fs)
f_noisy, mag_noisy = compute_spectrum(sig_noisy, fs)

# Нормируем для удобства (чтобы графики были в одном масштабе от 0 до 1)
mag_short /= np.max(mag_short)
mag_medium /= np.max(mag_medium)
mag_long /= np.max(mag_long)
mag_noisy /= np.max(mag_noisy)

# 3. Построение графиков (Сетка 2 строки x 3 колонки)
fig, axs = plt.subplots(2, 3, figsize=(18, 10))

# --- ВЕРХНИЙ РЯД ---

# График 1: Все вместе (чтобы было видно разницу)
axs[0, 0].plot(f_short, mag_short, label='N/2 (Short)', alpha=0.8, color='tab:blue')
axs[0, 0].plot(f_medium, mag_medium, label='N (Medium)', alpha=0.8, color='tab:orange')
axs[0, 0].plot(f_long, mag_long, label='N*2 (Long)', alpha=0.8, color='tab:green')
axs[0, 0].plot(f_noisy, mag_noisy, label='Noisy', alpha=0.5, linestyle='--', color='black')
axs[0, 0].set_title('All Spectra (Comparison)')
axs[0, 0].set_xlabel('Frequency (Hz)')
axs[0, 0].set_ylabel('Normalized Magnitude')
axs[0, 0].legend()
axs[0, 0].grid(True)
axs[0, 0].set_xlim(0, 500)

# График 2: Только короткие (N/2)
axs[0, 1].plot(f_short, mag_short, color='tab:blue')
axs[0, 1].set_title('N/2 (Short symbols)')
axs[0, 1].set_xlabel('Frequency (Hz)')
axs[0, 1].set_ylabel('Normalized Magnitude')
axs[0, 1].grid(True)
axs[0, 1].set_xlim(0, 500)

# График 3: Только средние (N)
axs[0, 2].plot(f_medium, mag_medium, color='tab:orange')
axs[0, 2].set_title('N (Medium symbols)')
axs[0, 2].set_xlabel('Frequency (Hz)')
axs[0, 2].set_ylabel('Normalized Magnitude')
axs[0, 2].grid(True)
axs[0, 2].set_xlim(0, 500)

# --- НИЖНИЙ РЯД ---

# График 4: Только длинные (N*2)
axs[1, 0].plot(f_long, mag_long, color='tab:green')
axs[1, 0].set_title('N*2 (Long symbols)')
axs[1, 0].set_xlabel('Frequency (Hz)')
axs[1, 0].set_ylabel('Normalized Magnitude')
axs[1, 0].grid(True)
axs[1, 0].set_xlim(0, 500)

# График 5: Только зашумленный (Noisy Received)
axs[1, 1].plot(f_noisy, mag_noisy, color='black')
axs[1, 1].set_title('Noisy Received Signal')
axs[1, 1].set_xlabel('Frequency (Hz)')
axs[1, 1].set_ylabel('Normalized Magnitude')
axs[1, 1].grid(True)
axs[1, 1].set_xlim(0, 500)

# График 6: Отключаем пустую ячейку, чтобы не было белого квадрата
axs[1, 2].axis('off') 

# Автоматически выравниваем отступы
plt.tight_layout()

# Сохраняем картинку в файл
os.mkdir("plots")
output_file = "spectrum_plots.png"
plt.savefig(output_file, dpi=300)
print(f"Графики успешно сохранены в файл: {output_file}")