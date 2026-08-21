# System monitoringu warunków środowiskowych z interfejsem Forth (STM32F767ZI)

System mikroprocesorowy do monitorowania temperatury, wilgotności i ciśnienia
atmosferycznego, z interaktywną obsługą w języku **Forth** przez UART. Pomiary
z czujników AHT20 i BMP280 (I2C) prezentowane są na wyświetlaczu Nokia 5110,
a przekroczenie konfigurowalnych progów sygnalizowane jest diodą RGB i buzzerem.
Progi zapisywane są w pamięci Flash, a całością steruje się słowami Forth
przez terminal szeregowy.

Projekt wykorzystuje interpreter **BCForth** autorstwa Bogusława Cyganka,
dostępny pod adresem https://github.com/BogCyg/BCForth (licencja MIT).
