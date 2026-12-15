. (Join-Path $PSScriptRoot '..\..\common\ShellIntegration.ps1')
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes
Add-Type -AssemblyName WindowsBase
$references=@([System.Windows.Automation.AutomationElement].Assembly.Location,[System.Windows.Automation.ControlType].Assembly.Location,[System.Windows.Rect].Assembly.Location)
Add-Type -Path (Join-Path $PSScriptRoot '..\15-deplacement-alt\MouseInput.cs') -ReferencedAssemblies $references
function Move-DragPointer($From,$To) {
    for ($step=1;$step -le 8;++$step) {
        $point=New-Object FileSpacerRegression.MousePoint
        $point.X=[int]($From.X+($To.X-$From.X)*$step/8)
        $point.Y=[int]($From.Y+($To.Y-$From.Y)*$step/8)
        [FileSpacerRegression.AltDragInput]::Move($point)
        Start-Sleep -Milliseconds 35
    }
}
function Get-DragPoint([IntPtr]$Window,[string]$Name='') {
    $body=Use-UiView $Window {param($view) $view.Window}
    if ($Name) { return [FileSpacerRegression.AltDragInput]::ItemPoint($body,$Name) }
    return [FileSpacerRegression.AltDragInput]::BackgroundPoint($body)
}
