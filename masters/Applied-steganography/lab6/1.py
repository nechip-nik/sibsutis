"""
Лабораторная работа: Стеганография в аудиофайлах
Сокрытие изображения в спектрограмме и текста методом эхо-сигналов

Алиса: Создание стегоконтейнера
Боб: Стегоанализ и извлечение сообщений
"""

import numpy as np
import wave
from PIL import Image
import os
from scipy import signal
import matplotlib.pyplot as plt


class Alice:
    """Алиса - создатель стегоконтейнера"""
    
    def __init__(self, sample_rate=44100):
        """
        Инициализация с частотой дискретизации
        sample_rate: 44100 Гц (стандарт CD-качества)
        """
        self.sample_rate = sample_rate
        self.params = {
            'pixel_duration_ms': 20,      # 10-30 мс
            'freq_min': 500,               # Нижняя граница частот
            'freq_max': 4000,              # Верхняя граница частот
            'delay0_ms': 50,               # Задержка для бита '0' (40-60 мс)
            'delay1_ms': 100,              # Задержка для бита '1' (80-120 мс)
            'echo_amp': 0.2,               # Ослабление эха (15-25%)
            'bit_duration_ms': 300,        # Длительность бита (200-400 мс)
            'carrier_amp': 0.05,           # Амплитуда несущего сигнала
            'silence_duration': 0.5        # Пауза между частями (сек)
        }
    
    def create_hann_window(self, length):
        """Создание окна Ханна для плавного нарастания/затухания"""
        return np.hanning(length)
    
    def image_to_audio(self, image_path, output_path):
        """
        Преобразование черно-белого изображения в аудиосигнал
        Каждый пиксель кодируется синусоидальным тоном определенной частоты
        """
        print("\n  [Алиса] Начинаю преобразование изображения...")
        
        # Загрузка и подготовка изображения
        img = Image.open(image_path).convert('L')  # Черно-белое
        img = img.resize((128, 128), Image.Resampling.LANCZOS)
        img_array = np.array(img)
        height, width = img_array.shape
        
        print(f"    Размер изображения: {width}×{height} пикселей")
        
        # Параметры аудиосигнала
        pixel_duration = self.params['pixel_duration_ms'] / 1000
        samples_per_pixel = int(self.sample_rate * pixel_duration)
        
        # Общее количество семплов
        total_samples = height * width * samples_per_pixel
        audio = np.zeros(total_samples, dtype=np.float32)
        
        # Диапазон частот
        freq_min = self.params['freq_min']
        freq_max = self.params['freq_max']
        freq_range = freq_max - freq_min
        
        print(f"    Длительность тона: {self.params['pixel_duration_ms']} мс")
        print(f"    Диапазон частот: {freq_min}-{freq_max} Гц")
        
        # Создание окна Ханна
        window = self.create_hann_window(samples_per_pixel)
        
        # Преобразование каждого пикселя в звуковой тон
        for i in range(height):
            for j in range(width):
                # Яркость пикселя (0-255) → частота (freq_min-freq_max)
                pixel_value = img_array[i, j]
                frequency = freq_min + (pixel_value / 255.0) * freq_range
                
                # Генерация синусоидального тона
                t = np.linspace(0, pixel_duration, samples_per_pixel, endpoint=False)
                tone = 0.5 * np.sin(2 * np.pi * frequency * t)
                
                # Применение окна Ханна для плавного начала и конца
                tone = tone * window
                
                # Вставка тона в аудиопоток
                start_idx = (i * width + j) * samples_per_pixel
                audio[start_idx:start_idx + samples_per_pixel] = tone
        
        # Сохранение WAV файла
        audio_int16 = (audio * 32767).astype(np.int16)
        
        with wave.open(output_path, 'wb') as wav_file:
            wav_file.setnchannels(1)          # Моно
            wav_file.setsampwidth(2)          # 2 байта на семпл (16-bit)
            wav_file.setframerate(self.sample_rate)
            wav_file.writeframes(audio_int16.tobytes())
        
        duration = len(audio) / self.sample_rate
        print(f"    Аудио сохранено: {output_path}")
        print(f"    Длительность: {duration:.1f} секунд")
        
        return img_array.shape
    
    def text_to_echo_audio(self, message, output_path):
        """
        Встраивание текста в аудиосигнал методом эхо-сигналов
        Бит '0' - короткая задержка эха
        Бит '1' - длинная задержка эха
        """
        print("\n  [Алиса] Начинаю встраивание текста методом эхо...")
        
        # Преобразование текста в бинарную строку
        binary = ''
        for char in message:
            binary += format(ord(char), '08b')
        
        # Добавление маркера конца сообщения (16 бит: 1111111111111110)
        binary += '1111111111111110'
        
        print(f"    Сообщение: '{message}'")
        print(f"    Длина сообщения: {len(message)} символов")
        print(f"    Бинарная строка: {len(binary)} бит")
        
        # Параметры кодирования
        bit_samples = int(self.sample_rate * self.params['bit_duration_ms'] / 1000)
        delay0_samples = int(self.sample_rate * self.params['delay0_ms'] / 1000)
        delay1_samples = int(self.sample_rate * self.params['delay1_ms'] / 1000)
        
        print(f"    Длительность бита: {self.params['bit_duration_ms']} мс")
        print(f"    Задержка для '0': {self.params['delay0_ms']} мс")
        print(f"    Задержка для '1': {self.params['delay1_ms']} мс")
        print(f"    Амплитуда эха: {self.params['echo_amp']*100:.0f}%")
        
        # Создание аудиосигнала для текста
        total_bit_samples = len(binary) * bit_samples
        text_audio = np.zeros(total_bit_samples, dtype=np.float32)
        
        for bit_idx, bit in enumerate(binary):
            start = bit_idx * bit_samples
            
            # Генерация несущего сигнала (белый шум)
            carrier = np.random.randn(bit_samples) * self.params['carrier_amp']
            
            # Выбор задержки в зависимости от бита
            delay = delay0_samples if bit == '0' else delay1_samples
            
            # Добавление основного сигнала
            text_audio[start:start + bit_samples] = carrier
            
            # Добавление эха
            echo_start = start + delay
            if echo_start < len(text_audio):
                echo_end = min(echo_start + bit_samples, len(text_audio))
                available = echo_end - echo_start
                text_audio[echo_start:echo_end] += carrier[:available] * self.params['echo_amp']
        
        # Нормализация текстовой части
        max_val = np.max(np.abs(text_audio))
        if max_val > 0:
            text_audio = text_audio / max_val * 0.3
        
        # Сохранение
        audio_int16 = (text_audio * 32767).astype(np.int16)
        
        with wave.open(output_path, 'wb') as wav_file:
            wav_file.setnchannels(1)
            wav_file.setsampwidth(2)
            wav_file.setframerate(self.sample_rate)
            wav_file.writeframes(audio_int16.tobytes())
        
        print(f"    Аудио с текстом сохранено: {output_path}")
        
        return len(binary)
    
    def create_container(self, image_path, text_message, output_path):
        """
        Создание полного стегоконтейнера:
        1. Изображение → аудио
        2. Текст → эхо-аудио
        3. Объединение с паузой между частями
        """
        print("\n" + "="*60)
        print("АЛИСА: Создание стегоконтейнера")
        print("="*60)
        
        # Шаг 1: Преобразование изображения в аудио
        temp_image_audio = "temp_image_audio.wav"
        self.image_to_audio(image_path, temp_image_audio)
        
        # Шаг 2: Создание эхо-аудио для текста
        temp_text_audio = "temp_text_audio.wav"
        self.text_to_echo_audio(text_message, temp_text_audio)
        
        # Шаг 3: Объединение аудиофайлов
        print("\n  [Алиса] Объединяю аудиофайлы...")
        
        # Загрузка аудио с изображением
        with wave.open(temp_image_audio, 'rb') as wav:
            frames = wav.readframes(wav.getnframes())
            image_audio = np.frombuffer(frames, dtype=np.int16).astype(np.float32) / 32767
        
        # Загрузка аудио с текстом
        with wave.open(temp_text_audio, 'rb') as wav:
            frames = wav.readframes(wav.getnframes())
            text_audio = np.frombuffer(frames, dtype=np.int16).astype(np.float32) / 32767
        
        # Создание паузы между частями
        silence_samples = int(self.sample_rate * self.params['silence_duration'])
        silence = np.zeros(silence_samples, dtype=np.float32)
        
        # Объединение
        combined = np.concatenate([image_audio, silence, text_audio])
        
        # Финальная нормализация
        combined = np.clip(combined, -0.95, 0.95)
        combined_int16 = (combined * 32767).astype(np.int16)
        
        # Сохранение итогового файла
        with wave.open(output_path, 'wb') as wav_file:
            wav_file.setnchannels(1)
            wav_file.setsampwidth(2)
            wav_file.setframerate(self.sample_rate)
            wav_file.writeframes(combined_int16.tobytes())
        
        # Очистка временных файлов
        os.remove(temp_image_audio)
        os.remove(temp_text_audio)
        
        print(f"\n  [Алиса] Стегоконтейнер создан: {output_path}")
        print(f"    Размер файла: {os.path.getsize(output_path) / 1024:.1f} КБ")
        print(f"    Общая длительность: {len(combined) / self.sample_rate:.1f} сек")
        
        return output_path


class Bob:
    """Боб - стегоаналитик и извлекатель сообщений"""
    
    def __init__(self, sample_rate=44100):
        self.sample_rate = sample_rate
        self.params = {
            'pixel_duration_ms': 20,
            'freq_min': 500,
            'freq_max': 4000,
            'delay0_ms': 50,
            'delay1_ms': 100,
            'bit_duration_ms': 300,
            'silence_duration': 0.5
        }
    
    def extract_image_from_spectrogram(self, audio_path, output_image_path):
        """
        Извлечение изображения из спектрограммы
        Анализ частот каждого сегмента и преобразование в яркость пикселя
        """
        print("\n  [Боб] Начинаю извлечение изображения...")
        
        # Загрузка аудиофайла
        with wave.open(audio_path, 'rb') as wav:
            frames = wav.readframes(wav.getnframes())
            audio = np.frombuffer(frames, dtype=np.int16).astype(np.float32) / 32767
        
        # Параметры изображения
        height, width = 128, 128
        samples_per_pixel = int(self.sample_rate * self.params['pixel_duration_ms'] / 1000)
        
        # Выделение части с изображением (до паузы)
        silence_samples = int(self.sample_rate * self.params['silence_duration'])
        image_end = height * width * samples_per_pixel + silence_samples
        image_audio = audio[:image_end]
        
        img_array = np.zeros((height, width), dtype=np.uint8)
        freq_min = self.params['freq_min']
        freq_max = self.params['freq_max']
        freq_range = freq_max - freq_min
        
        print(f"    Извлечение изображения {width}×{height}...")
        
        # Анализ каждого сегмента
        for i in range(height):
            for j in range(width):
                # Извлечение сегмента для пикселя (i, j)
                pixel_idx = i * width + j
                start = pixel_idx * samples_per_pixel
                segment = image_audio[start:start + samples_per_pixel]
                
                if len(segment) < samples_per_pixel:
                    continue
                
                # Вычисление спектрограммы
                fft_size = min(4096, len(segment))
                freqs, times, Sxx = signal.spectrogram(
                    segment, fs=self.sample_rate,
                    nperseg=fft_size, noverlap=fft_size//2
                )
                
                # Определение доминирующей частоты
                if Sxx.size > 0:
                    power = np.mean(Sxx, axis=1)
                    peak_idx = np.argmax(power)
                    detected_freq = freqs[peak_idx]
                    
                    # Ограничение частоты в заданном диапазоне
                    detected_freq = np.clip(detected_freq, freq_min, freq_max)
                    
                    # Преобразование частоты в яркость пикселя
                    pixel_value = int((detected_freq - freq_min) / freq_range * 255)
                    img_array[i, j] = np.clip(pixel_value, 0, 255)
            
            # Индикация прогресса
            if (i + 1) % 32 == 0:
                print(f"    Обработано строк: {i+1}/{height}")
        
        # Сохранение изображения
        img = Image.fromarray(img_array, mode='L')
        img.save(output_image_path)
        print(f"    Изображение сохранено: {output_image_path}")
        
        return img_array.shape
    
    def extract_text_from_echo(self, audio_path):
        """
        Извлечение текста методом анализа эхо-сигналов
        Используется автокорреляция для определения задержки эха
        """
        print("\n  [Боб] Начинаю извлечение текста из эхо-сигналов...")
        
        # Загрузка аудиофайла
        with wave.open(audio_path, 'rb') as wav:
            frames = wav.readframes(wav.getnframes())
            audio = np.frombuffer(frames, dtype=np.int16).astype(np.float32) / 32767
        
        # Параметры
        samples_per_pixel = int(self.sample_rate * self.params['pixel_duration_ms'] / 1000)
        image_samples = 128 * 128 * samples_per_pixel
        silence_samples = int(self.sample_rate * self.params['silence_duration'])
        
        # Выделение текстовой части (после паузы)
        text_start = image_samples + silence_samples
        text_audio = audio[text_start:]
        
        # Параметры битов
        bit_samples = int(self.sample_rate * self.params['bit_duration_ms'] / 1000)
        delay0_samples = int(self.sample_rate * self.params['delay0_ms'] / 1000)
        delay1_samples = int(self.sample_rate * self.params['delay1_ms'] / 1000)
        
        max_bits = len(text_audio) // bit_samples
        print(f"    Максимально возможных бит: {max_bits}")
        
        # Извлечение битов
        binary = ''
        
        for bit_idx in range(max_bits):
            start = bit_idx * bit_samples
            segment = text_audio[start:start + bit_samples]
            
            if len(segment) < bit_samples:
                break
            
            # Вычисление автокорреляции
            autocorr = np.correlate(segment, segment, mode='full')
            autocorr = autocorr[len(autocorr)//2:]
            
            # Нормализованная корреляция на задержках
            if autocorr[0] != 0:
                corr0 = autocorr[delay0_samples] / autocorr[0] if delay0_samples < len(autocorr) else 0
                corr1 = autocorr[delay1_samples] / autocorr[0] if delay1_samples < len(autocorr) else 0
            else:
                corr0, corr1 = 0, 0
            
            # Определение бита (большая корреляция = соответствующая задержка)
            bit = '0' if corr0 > corr1 else '1'
            binary += bit
            
            # Поиск маркера конца сообщения (1111111111111110)
            if len(binary) >= 16 and binary[-16:] == '1111111111111110':
                binary = binary[:-16]  # Удаляем маркер
                print(f"    Маркер конца найден на бите {bit_idx}")
                break
            
            # Отладка первых битов
            if bit_idx < 10:
                print(f"    Бит {bit_idx}: {'0' if corr0 > corr1 else '1'} "
                      f"(corr0={corr0:.4f}, corr1={corr1:.4f})")
        
        print(f"    Извлечено бит: {len(binary)}")
        
        # Декодирование битов в текст
        message = ''
        for i in range(0, len(binary), 8):
            if i + 8 <= len(binary):
                byte = binary[i:i+8]
                try:
                    char = chr(int(byte, 2))
                    if char.isprintable():  # Только печатные символы
                        message += char
                except ValueError:
                    continue
        
        print(f"    Извлеченный текст: '{message}'")
        
        return message
    
    def analyze_spectrogram(self, audio_path, output_image_path="spectrogram.png"):
        """
        Визуализация спектрограммы для анализа
        (для Боба - визуальное обнаружение изображения)
        """
        print("\n  [Боб] Строю спектрограмму для визуального анализа...")
        
        # Загрузка аудио
        with wave.open(audio_path, 'rb') as wav:
            frames = wav.readframes(wav.getnframes())
            audio = np.frombuffer(frames, dtype=np.int16).astype(np.float32) / 32767
        
        # Построение спектрограммы
        plt.figure(figsize=(12, 6))
        plt.specgram(audio, Fs=self.sample_rate, NFFT=2048, noverlap=1024, cmap='viridis')
        plt.colorbar(label='Интенсивность (дБ)')
        plt.ylabel('Частота (Гц)')
        plt.xlabel('Время (сек)')
        plt.title('Спектрограмма аудиофайла')
        plt.ylim(0, 5000)  # Ограничим до 5 кГц для наглядности
        plt.tight_layout()
        plt.savefig(output_image_path, dpi=150)
        plt.close()
        
        print(f"    Спектрограмма сохранена: {output_image_path}")
        print("    На спектрограмме должно быть видно изображение 128×128 пикселей")
        
        return output_image_path


def main():
    """Главная функция - выполнение лабораторной работы"""
    
    print("\n" + "="*60)
    print("ЛАБОРАТОРНАЯ РАБОТА: СТЕГАНОГРАФИЯ В АУДИОФАЙЛАХ")
    print("Сокрытие изображения и текстового сообщения")
    print("="*60)
    
    # Создание стегоконтейнера (Алиса)
    print("\n" + "▸"*30 + " РОЛЬ: АЛИСА " + "◂"*30)
    
    image_path = input("\nВведите путь к черно-белому изображению: ").strip().strip('"')
    text_message = input("Введите текстовое сообщение для сокрытия: ").strip()
    
    # Проверка входных данных
    if not os.path.exists(image_path):
        print(f"\nОшибка: файл '{image_path}' не найден!")
        print("Создаю тестовое изображение...")
        
        # Создание тестового изображения
        test_img = Image.new('L', (128, 128), 128)
        test_img.save('test_image.png')
        image_path = 'test_image.png'
        print(f"Создано тестовое изображение: {image_path}")
    
    if not text_message:
        text_message = "Hello, Steganography!"
        print(f"Использовано сообщение по умолчанию: '{text_message}'")
    
    # Создание стегоконтейнера
    alice = Alice()
    container_path = "stego_audio.wav"
    alice.create_container(image_path, text_message, container_path)
    
    # Извлечение сообщений (Боб)
    print("\n" + "▸"*30 + " РОЛЬ: БОБ " + "◂"*30)
    
    bob = Bob()
    
    # Визуальный анализ спектрограммы
    spectrogram_path = bob.analyze_spectrogram(container_path)
    
    # Извлечение изображения
    extracted_image = "extracted_image.png"
    bob.extract_image_from_spectrogram(container_path, extracted_image)
    
    # Извлечение текста
    extracted_text = bob.extract_text_from_echo(container_path)
    
    # Верификация результатов
    print("\n" + "="*60)
    print("ВЕРИФИКАЦИЯ РЕЗУЛЬТАТОВ")
    print("="*60)
    print(f"\nИсходное изображение: {os.path.basename(image_path)}")
    print(f"Извлеченное изображение: {extracted_image}")
    print(f"\nИсходный текст: '{text_message}'")
    print(f"Извлеченный текст: '{extracted_text}'")
    
    if extracted_text == text_message:
        print("\n✅ УСПЕХ! Текст извлечен корректно!")
    else:
        print("\n⚠️ ВНИМАНИЕ! Текст извлечен с ошибками")
        print(f"   Ожидалось: '{text_message}'")
        print(f"   Получено:  '{extracted_text}'")
    
    print("\n" + "="*60)
    print("ИНСТРУКЦИЯ ПО АНАЛИЗУ СПЕКТРОГРАММЫ")
    print("="*60)
    print("1. Откройте файл 'stego_audio.wav' в программе Audacity")
    print("2. Выберите меню: Анализ → Построить спектрограмму")
    print("3. Настройте параметры:")
    print("   - Размер БПФ: 2048")
    print("   - Окно: Ханна")
    print("   - Диапазон частот: 0-5000 Гц")
    print("4. На спектрограмме должно быть видно изображение 128×128")
    print(f"\nСпектрограмма сохранена в файл: {spectrogram_path}")
    print("="*60)


if __name__ == "__main__":
    main()