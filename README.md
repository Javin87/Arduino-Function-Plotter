# Arduino Graphical Calculator & Function Plotter on 2.4" ILI9341 LCD

This project is a **graphical calculator and function plotter** built with an Arduino and a 2.4-inch ILI9341 touchscreen LCD. Input mathematical expressions and instantly see the results and function graphs. Perfect for experimenting with math, electronics, and embedded programming! 🚀

## 🌐 Features

- **Advanced Calculator Functions**: `+`, `-`, `*`, `/`, powers, `sqrt()`, `abs()`, `log()`, `sin()`, `cos()`, parentheses, and more.
- **Graph Plotting**: Curves like `y = 1/x`, polynomials, trigonometric functions, logarithms.
- **Custom Touchscreen Keyboard**: Direct input on the screen.
- **Real-Time Display**: Instantly updates results and graphs.
- **User-Friendly Interface**: Medium-sized buttons optimized for touch input.
- **Expandable & Open**: Add new functions or customize the UI easily.

## 🧰 Hardware Used

- **Arduino Board** (Uno, Mega, or compatible)  
- **2.4-inch ILI9341 TFT LCD with Touchscreen**  
- Jumper wires & breadboard or PCB  

### Pin Connections

| Component      | Arduino Pin |
|----------------|-------------|
| TFT CS         | 10          |
| TFT DC         | 9           |
| TFT RST        | 8           |
| Touch IRQ      | 2           |
| Touch CS       | 7           |

> You can adjust these pins in the code if your setup is different.

## 📚 Libraries Used

- `LCDWIKI_GUI.h` – core GUI functions for TFT display  
- `LCDWIKI_KBV.h` – hardware driver for ILI9341  
- `TouchScreen.h` – handle touchscreen input  
- `math.h` – advanced math functions  

> Install these via Arduino IDE Library Manager.

## ⚙️ How It Works

1. Arduino initializes the **ILI9341 touchscreen** and displays a custom math keyboard.  
2. Users tap numbers, operators, and functions to input an expression.  
3. Press `=` to calculate the result.  
4. For graphable functions (`y = f(x)`), the curve is drawn in real-time.  
5. Supports negative numbers, fractions, and advanced math functions.  
6. Touchscreen buttons include **Backspace** and **Clear** for correcting input.  

## 📲 How to Use

1. Upload the Arduino sketch (`GraphicalCalculator.ino`) and required libraries.  
2. Connect and power the Arduino board.  
3. Use the touchscreen to enter expressions.  
4. View calculations and graphs instantly on the LCD.  

---

## 🛠️ Required Components
![](imgs/0.jpg)
![](imgs/0-1.jpg)

---

## 📷 Sample Images

![](imgs/1.jpg)
![](imgs/2.jpg)
![](imgs/3.jpg)
![](imgs/4.jpg)
![](imgs/5.jpg)
![](imgs/6.jpg)
![](imgs/7.jpg)
![](imgs/8.jpg)
![](imgs/9.jpg)
![](imgs/10.jpg)
![](imgs/11.jpg)
![](imgs/12.jpg)
![](imgs/13.jpg)
![](imgs/14.jpg)
![](imgs/15.jpg)

---

## 💡 Future Improvements

- Zoom and pan graphs  
- Export graphs to SD card  
- Plot multiple functions at once  
- Color themes and UI customization  

## 📬 Feedback & Suggestions

Have **ideas**, **feedback**, **questions**, or **bug reports**? Reach out here:  

**📧 javinxjavin@gmail.com**  

Your input will help improve the project and inspire new features! 🚀

## 📃 License

MIT License
