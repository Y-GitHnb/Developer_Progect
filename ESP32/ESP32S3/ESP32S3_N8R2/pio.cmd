@echo off
set "PIO_EXE=C:\Users\Lenovo\.platformio\penv\Scripts\pio.exe"

if not exist "%PIO_EXE%" (
    echo pio.exe not found: %PIO_EXE%
    exit /b 1
)

"%PIO_EXE%" %*
