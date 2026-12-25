Attribute VB_Name = "Colors"
Dim f As UserForm1

Sub ShowColors()
    Dim c, i
    Set f = New UserForm1
    f.Caption = "Fonts"
    Open "Z:\tmp\claude-1000\s\974576971022\scratchpad\macro\colors.txt" For Output As #1
    Set c = f.Controls.Add("Forms.Label.1", "l1", True): c.Caption = "Red one": c.Top = 80: c.Left = 5
    Print #1, "new label: fore " & Hex(c.ForeColor) & " back " & Hex(c.BackColor) & " style " & c.BackStyle
    c.ForeColor = RGB(255, 0, 0): c.BackColor = RGB(255, 255, 0)
    Print #1, "after set: fore " & Hex(c.ForeColor) & " back " & Hex(c.BackColor) & " style " & c.BackStyle
    Set c = f.Controls.Add("Forms.Label.1", "l2", True): c.Caption = "&HFF": c.Top = 100: c.Left = 5: c.ForeColor = &HFF&: c.BackColor = &HFFFF&
    Set c = f.Controls.Add("Forms.Label.1", "l3", True): c.Caption = "System": c.Top = 80: c.Left = 90: c.ForeColor = &H8000000D: c.BackColor = &H80000018
    Set c = f.Controls.Add("Forms.CheckBox.1", "k1", True): c.Caption = "Red box": c.Top = 100: c.Left = 90: c.ForeColor = &HFF&: c.BackColor = &HFFFF&
    f.CommandButton1.ForeColor = &HFF&: f.CommandButton1.BackColor = &HFFFF&
    Close #1
    f.Show
End Sub
