Attribute VB_Name = "AllControls"
Dim f As UserForm1

Function add(kind, name, l, t, w, h)
    Set add = f.Controls.add("Forms." & kind & ".1", name, True)
    add.Left = l: add.Top = t: add.Width = w: add.Height = h
End Function

Sub ShowAll()
    Dim i, c
    Set f = New UserForm1
    f.Width = 420: f.Height = 330: f.Caption = "All controls"
    f.Controls("TextBox1").Left = 12: f.Controls("TextBox1").Top = 24: f.Controls("TextBox1").Width = 110
    f.Controls("CommandButton1").Left = 12: f.Controls("CommandButton1").Top = 264: f.Controls("CommandButton1").Accelerator = "C"
    add("Label", "la", 12, 8, 110, 14).Caption = "Length in mm:"
    Set c = add("ComboBox", "cb", 12, 50, 110, 18)
    For i = 1 To 12: c.AddItem "Item " & i: Next
    c.ListIndex = 1
    Set c = add("ListBox", "lb", 12, 76, 110, 66)
    For i = 1 To 12: c.AddItem "Line " & i: Next
    Set c = add("TextBox", "ml", 12, 150, 110, 60): c.MultiLine = True: c.ScrollBars = 2: c.EnterKeyBehavior = True
    c.Text = "First line" & vbCrLf & "Second line with some more words to wrap"
    Set c = add("TextBox", "pw", 12, 218, 110, 18): c.PasswordChar = "*": c.Text = "secret"
    add("CheckBox", "ck", 140, 8, 110, 18).Caption = "Check me"
    add("OptionButton", "o1", 140, 28, 110, 18).Caption = "First option"
    add("OptionButton", "o2", 140, 46, 110, 18).Caption = "Second option"
    add("ToggleButton", "tb", 140, 68, 90, 22).Caption = "Toggle"
    add("Frame", "fr", 140, 98, 110, 50).Caption = "Frame"
    f.Controls("fr").Controls.add("Forms.CheckBox.1", "fc", True).Caption = "Inside"
    add "ScrollBar", "sb", 140, 158, 110, 14
    f.Controls("sb").Max = 100
    add "SpinButton", "sp", 140, 180, 16, 30
    add "TabStrip", "ts", 264, 8, 130, 60
    Set c = add("MultiPage", "mp", 264, 78, 130, 90)
    c.Pages(0).Controls.add("Forms.TextBox.1", "mt", True).Text = "on page 1"
    c.Pages(1).Controls.add("Forms.CheckBox.1", "mc", True).Caption = "on page 2"
    add "Image", "im", 264, 178, 60, 40
    Set c = add("ComboBox", "cl", 264, 228, 110, 18): c.Style = 2
    For i = 1 To 5: c.AddItem "Choice " & i: Next
    f.Show
End Sub
