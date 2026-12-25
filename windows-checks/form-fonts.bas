Attribute VB_Name = "Fonts"
Dim f As UserForm1

Function add(kind, name, l, t, w, h)
    Set add = f.Controls.add("Forms." & kind & ".1", name, True)
    add.Left = l: add.Top = t: add.Width = w: add.Height = h
End Function

Sub ShowFonts()
    Dim c
    Set f = New UserForm1
    f.Width = 420: f.Height = 330: f.Caption = "Fonts"
    f.Controls("TextBox1").Left = 12: f.Controls("TextBox1").Top = 24: f.Controls("TextBox1").Width = 110
    f.Controls("CommandButton1").Left = 12: f.Controls("CommandButton1").Top = 264: f.Controls("CommandButton1").Accelerator = "B"
    f.Controls("TextBox1").TextAlign = 3: f.Controls("TextBox1").Text = "right 12.5"
    add("Label", "l1", 12, 4, 110, 14).Caption = "Plain label"
    Set c = add("Label", "l2", 12, 50, 110, 20): c.Caption = "Bold label": c.Font.Bold = True
    Set c = add("Label", "l3", 12, 72, 110, 30): c.Caption = "Size 16": c.Font.Size = 16
    Set c = add("Label", "l4", 12, 104, 110, 14): c.Caption = "Red label": c.ForeColor = RGB(255, 0, 0)
    Set c = add("Label", "l5", 12, 122, 110, 14): c.Caption = "Centered": c.TextAlign = 2: c.BackColor = RGB(255, 255, 160)
    Set c = add("Label", "l6", 12, 140, 110, 14): c.Caption = "Right": c.TextAlign = 3: c.BackColor = RGB(255, 255, 160)
    Set c = add("Label", "l7", 12, 158, 110, 14): c.Caption = "Italic, underlined": c.Font.Italic = True: c.Font.Underline = True
    Set c = add("Label", "l8", 12, 176, 110, 30): c.Caption = "A longer label that needs more than one line": c.BackColor = RGB(200, 255, 200)
    Set c = add("Label", "l9", 12, 212, 110, 14): c.Caption = "Key": c.Accelerator = "K"
    Set c = add("Label", "la", 12, 230, 110, 14): c.Caption = "Disabled": c.Enabled = False
    Set c = add("TextBox", "t2", 140, 4, 110, 18): c.Text = "Bold text": c.Font.Bold = True
    Set c = add("TextBox", "t3", 140, 28, 110, 28): c.Text = "Size 16": c.Font.Size = 16
    Set c = add("TextBox", "t4", 140, 60, 110, 18): c.Text = "Blue text": c.ForeColor = RGB(0, 0, 255)
    Set c = add("TextBox", "t5", 140, 84, 110, 18): c.Text = "centered": c.TextAlign = 2
    Set c = add("TextBox", "t6", 140, 108, 110, 18): c.Text = "disabled": c.Enabled = False
    Set c = add("TextBox", "t7", 140, 132, 110, 18): c.Text = "Yellow": c.BackColor = RGB(255, 255, 160)
    Set c = add("TextBox", "t8", 140, 156, 110, 18): c.MaxLength = 4: c.Text = "max4"
    Set c = add("CheckBox", "k1", 140, 180, 110, 18): c.Caption = "Accelerator": c.Accelerator = "A"
    Set c = add("CheckBox", "k2", 140, 200, 110, 18): c.Caption = "disabled": c.Enabled = False
    Set c = add("CheckBox", "k3", 140, 220, 110, 18): c.Caption = "Bold": c.Font.Bold = True
    Set c = add("CommandButton", "b1", 264, 4, 110, 24): c.Caption = "Bold": c.Font.Bold = True
    Set c = add("CommandButton", "b2", 264, 34, 110, 40): c.Caption = "Two lines of text on this button": c.WordWrap = True
    Set c = add("CommandButton", "b3", 264, 80, 110, 24): c.Caption = "Disabled": c.Enabled = False
    Set c = add("CommandButton", "b4", 264, 110, 110, 24): c.Caption = "Default": c.Default = True
    Set c = add("ToggleButton", "g1", 264, 140, 110, 24): c.Caption = "Pressed": c.Value = True
    Set c = add("ComboBox", "c1", 264, 170, 110, 18): c.Text = "Bold": c.Font.Bold = True
    Set c = add("Frame", "f1", 264, 194, 110, 40): c.Caption = "Bold frame": c.Font.Bold = True
    f.Show
End Sub
