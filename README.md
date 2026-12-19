1. Tautan repositori GitHub : https://github.com/Msyafqadss-M5/ECO-DRIVE-Kendali-Motor-DC-dengan-Driver-L298-di-Proteus.git
2. README singkat: deskripsi proyek, cara kerja, tangkapan layar rangkaian dan simulasi, serta kendala. 
ECO-DRIVE
Kendali Motor DC dengan Driver L298 di Proteus
1. Deskripsi Proyek
ECO-DRIVE merupakan proyek simulasi sistem kendali motor DC menggunakan Arduino Uno dan driver L298 di Proteus Professional.
Proyek ini dirancang untuk mempelajari pengendalian arah putaran, kecepatan motor DC, penggunaan throttle, serta sistem berhenti darurat melalui pemrograman Arduino C++.
2. Komponen yang Digunakan
Komponen	Fungsi
Arduino Uno	Mikrokontroler utama
Driver L298	Pengendali arah dan kecepatan motor
Motor DC	Aktuator penggerak
LCD 16x2	Menampilkan mode, arah, dan persentase kecepatan
Potensiometer	Simulasi throttle
Push Button 1	Mengganti mode operasi
Push Button 2	Mengaktifkan dan menonaktifkan berhenti darurat
3. Konfigurasi Pin
Pin Arduino	Koneksi
D10	IN1 L298
D9	IN2 L298
A0	Potensiometer
D2	Tombol mode
D3	Tombol darurat
D12	LCD RS
D11	LCD E
D8	LCD D4
D7	LCD D5
D6	LCD D6
D5	LCD D7
4. Cara Kerja Sistem
Sistem menggunakan Arduino Uno sebagai pengendali utama yang mengatur motor DC melalui driver L298.
A. Mode Otomatis
Motor menjalankan siklus otomatis yang terdiri dari delapan fase:
1.	Motor diam.
2.	Akselerasi maju.
3.	Kecepatan maju konstan.
4.	Deselerasi maju.
5.	Jeda sebelum perubahan arah.
6.	Akselerasi mundur.
7.	Kecepatan mundur konstan.
8.	Deselerasi mundur.
B. Mode Manual
Potensiometer digunakan sebagai throttle untuk mengatur kecepatan motor secara bertahap melalui sinyal PWM.
Tombol mode digunakan untuk berpindah antara mode otomatis, manual maju, dan manual mundur.
C. Pengendalian Arah Motor
Driver L298 mengatur arah putaran motor melalui pin IN1 dan IN2. Sistem memastikan motor berhenti terlebih dahulu sebelum perubahan arah dilakukan.
D. Sistem Berhenti Darurat
Tombol darurat digunakan untuk menghentikan motor. Tombol yang sama dapat ditekan kembali untuk menonaktifkan kondisi darurat dan mengembalikan sistem ke mode otomatis.
E. Tampilan LCD
LCD 16x2 menampilkan:
•	Mode operasi (OTO atau MAN).
•	Arah putaran motor.
•	Persentase kecepatan motor.
•	Status DARURAT ketika tombol berhenti darurat aktif.
F. Pengaturan Waktu dan Monitoring
Program menggunakan millis() untuk mengatur perubahan fase, akselerasi, deselerasi, dan pembaruan tampilan tanpa menggunakan delay() di dalam loop utama.
Program juga menyediakan pencatatan data melalui Serial Monitor dalam format CSV yang berisi waktu, fase, arah, dan nilai PWM.
5. Pengujian Sistem
Pengujian dilakukan melalui simulasi Proteus untuk memastikan fungsi sistem berjalan sesuai rancangan.
Pengujian meliputi:
1.	Memastikan motor berada dalam kondisi berhenti saat awal program.
2.	Menguji akselerasi dan peningkatan kecepatan motor.
3.	Menguji kecepatan konstan dan pengaturan PWM.
4.	Menguji proses deselerasi dan jeda.
5.	Menguji perubahan arah putaran motor.
6.	Menguji tombol berhenti darurat.
6. Kendala Selama Pengerjaan
Kendala yang ditemui selama pengerjaan meliputi penyesuaian koneksi Arduino dengan driver L298, pengaturan sinyal PWM, konfigurasi LCD 16x2, serta pengaturan perubahan arah motor agar tidak terjadi pergantian arah secara langsung ketika motor masih berputar.
Penyelesaian dilakukan melalui pemeriksaan koneksi rangkaian, penyesuaian kode program, dan pengujian simulasi secara bertahap.
“Kendala yang belum selesai LCD 16x2”

