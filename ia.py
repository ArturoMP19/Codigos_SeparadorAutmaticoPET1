import cv2               # Librería para trabajar con visión por computadora
import torch             # Framework para cargar el modelo YOLOv5
import serial            # Para comunicación serial con Arduino
import time              # Para manejar tiempos y pausas
import pathlib           # Para trabajar con rutas de archivos

# Evita errores de rutas en Windows al usar modelos PyTorch descargados
pathlib.PosixPath = pathlib.WindowsPath

# Configura la conexión serial con Arduino
arduino = serial.Serial("COM4", 9600)  # Asegúrate de que sea el COM correcto
time.sleep(2)  # Espera 2 segundos a que el Arduino reinicie al conectarse

# Carga el modelo YOLOv5 entrenado específicamente para detectar "Botellas"
model = torch.hub.load('ultralytics/yolov5', 'custom', path='best.pt', force_reload=True)
model.to('cpu')           # Usa la CPU para correr el modelo
model.conf = 0.5          # Nivel de confianza mínimo para aceptar una detección

# Inicia la captura de video desde la cámara principal (0)
# Puedes cambiarlo por una dirección IP si usas una cámara WiFi
cap = cv2.VideoCapture(0)

# Variables para controlar la frecuencia con la que se envía la señal al Arduino
ultimo_envio = 0
espera = 15  # tiempo de espera en segundos entre señales si quieres limitar envíos

# Bucle principal de detección
while True:
    ret, frame = cap.read()  # Lee un fotograma de la cámara
    if not ret:
        break  # Si hay error en la cámara, termina

    frame = cv2.resize(frame, (640, 420))  # Redimensiona para mejor procesamiento
    results = model(frame)                 # Ejecuta el modelo sobre la imagen

    # Revisa todas las detecciones encontradas
    for det in results.xyxy[0]:
        x1, y1, x2, y2, conf, cls = det         # Coordenadas de la caja, confianza, clase
        label = model.names[int(cls)]          # Nombre de la clase detectada
        conf = float(conf)                     # Convierte la confianza a flotante

        print(f"Detectado: {label} - Confianza: {conf:.2f}")  # Muestra lo detectado

        # Si el objeto detectado es una botella y la confianza es alta, se envía señal
        if label == "Botella" and conf >= 0.70:
            arduino.write(b"Activar\n")       # Envía el comando al Arduino
            print("Señal enviada al Arduino") # Confirma el envío

        # Dibuja la caja de detección y etiqueta en la imagen
        x1, y1, x2, y2 = map(int, [x1, y1, x2, y2])  # Convierte coordenadas a enteros
        cv2.rectangle(frame, (x1, y1), (x2, y2), (0, 255, 0), 2)  # Dibuja rectángulo
        cv2.putText(frame, f"{label} {conf:.2f}", (x1, y1 - 10),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.9, (0, 255, 0), 2)  # Escribe etiqueta

    # Muestra el video en una ventana llamada "Deteccion de Botellas"
    cv2.imshow("Deteccion de Botellas", frame)

    # Si el usuario presiona la tecla 'q', se cierra el programa
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

    # Pequeña pausa para no saturar el CPU
    time.sleep(0.05)

# Libera la cámara, cierra conexión serial y destruye ventanas
cap.release()
arduino.close()
cv2.destroyAllWindows()
