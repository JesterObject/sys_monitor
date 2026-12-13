import time
import psutil
import serial
import serial.tools.list_ports

BAUDRATE = 115200
STM32_VID = 0x0483  # Стандартный Vendor ID STMicroelectronics
STM32_PID = 0x5740  # Стандартный Product ID для USB CDC (Virtual COM Port)

def find_stm32_port():
    """Ищет COM/ttyACM порт платы STM32 в Windows и Linux."""
    ports = serial.tools.list_ports.comports()
    
    # 1. Точный поиск по VID:PID (работает и в Windows, и в Linux)
    for port in ports:
        if port.vid == STM32_VID and port.pid == STM32_PID:
            return port.device

    # 2. Резервный поиск по описанию (если PID меняли в CubeMX)
    for port in ports:
        desc = (port.description or "").lower()
        manuf = (port.manufacturer or "").lower()
        if "stm32" in desc or "stmicroelectronics" in manuf or "virtual com" in desc:
            return port.device

    return None

def get_stats():
    cpu = int(round(psutil.cpu_percent(interval=0.5)))

    ram = psutil.virtual_memory()
    ram_pct = int(round(ram.percent))
    ram_used_10 = int(round((ram.used / (1024 ** 3)) * 10))
    ram_tot_10 = int(round((ram.total / (1024 ** 3)) * 10))

    swap = psutil.swap_memory()
    swap_pct = int(round(swap.percent))
    swap_used_10 = int(round((swap.used / (1024 ** 3)) * 10))
    swap_tot_10 = int(round((swap.total / (1024 ** 3)) * 10))

    return f"C:{cpu};R:{ram_pct},{ram_used_10},{ram_tot_10};S:{swap_pct},{swap_used_10},{swap_tot_10}\n"

def main():
    while True:
        port_name = find_stm32_port()
        if not port_name:
            print("Плата STM32 не найдена. Повторный поиск через 2 сек...")
            time.sleep(2)
            continue

        try:
            with serial.Serial(port_name, BAUDRATE, timeout=1) as ser:
                print(f"Подключено к {port_name}")
                while True:
                    msg = get_stats()
                    ser.write(msg.encode("ascii"))
                    print(msg)
                    time.sleep(1)
        except (serial.SerialException, OSError) as e:
            print(f"Соединение с {port_name} разорвано ({e}). Переподключение...")
            time.sleep(2)

if __name__ == "__main__":
    main()