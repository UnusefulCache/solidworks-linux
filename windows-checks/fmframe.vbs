On Error Resume Next
Set f = CreateObject("Forms.Frame.1")
WScript.Echo "frame " & Hex(Err.Number): Err.Clear
Set c = f.Controls.Add("Forms.Label.1", "l1", True)
WScript.Echo "label " & Hex(Err.Number) & " " & Err.Description: Err.Clear
x = c.ForeColor
WScript.Echo "MARK1"
c.ForeColor = 255
WScript.Echo "MARK2 " & Hex(Err.Number): Err.Clear
WScript.Echo "fore " & Hex(c.ForeColor)
c.BackColor = 65535: WScript.Echo "back " & Hex(Err.Number) & " " & Hex(c.BackColor): Err.Clear
c.Caption = "abc": WScript.Echo "caption " & Hex(Err.Number) & " " & c.Caption: Err.Clear
c.Accelerator = "b": WScript.Echo "accelerator " & Hex(Err.Number) & " " & c.Accelerator: Err.Clear
c.ForeColor = 255: WScript.Echo "again " & Hex(Err.Number) & " " & Hex(c.ForeColor): Err.Clear
Set k = f.Controls.Add("Forms.CheckBox.1", "k1", True)
k.ForeColor = 255: WScript.Echo "check box " & Hex(Err.Number) & " " & Hex(k.ForeColor): Err.Clear
