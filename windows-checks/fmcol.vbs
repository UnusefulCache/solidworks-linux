On Error Resume Next
For Each n In Array("Forms.Label.1", "Forms.CommandButton.1", "Forms.CheckBox.1", "Forms.TextBox.1", "Forms.Image.1", "Forms.Frame.1", "Forms.ScrollBar.1", "Forms.SpinButton.1")
  Err.Clear
  Set c = CreateObject(n)
  If Err.Number <> 0 Then
    WScript.Echo n & ": create " & Hex(Err.Number) & " " & Err.Description
  Else
    s = n & ": fore " & Hex(c.ForeColor) & " back " & Hex(c.BackColor)
    Err.Clear: c.ForeColor = 255: s = s & " | set fore " & Hex(Err.Number)
    Err.Clear: c.BackColor = 65535: s = s & " back " & Hex(Err.Number)
    s = s & " -> fore " & Hex(c.ForeColor) & " back " & Hex(c.BackColor)
    Err.Clear: c.Caption = "abc": s = s & " caption " & c.Caption
    Err.Clear: c.MousePointer = 2: s = s & " pointer " & c.MousePointer
    Err.Clear: c.BackStyle = 0: s = s & " style " & c.BackStyle
    Err.Clear: c.ForeColor = &H80000005: s = s & " system " & Hex(c.ForeColor)
    WScript.Echo s
  End If
Next
