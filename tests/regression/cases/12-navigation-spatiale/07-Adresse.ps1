# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $PSScriptRoot '..\..\common\EssentialUi.ps1')
$failure=$null;$dialog=[IntPtr]::Zero
function Submit-Address([string]$Text,[bool]$Control=$false) {
    Activate-Ui $script:addressOwner
    [FileSpacerRegression.Native]::Keys($script:addressOwner,0x4C,$true,$false)
    $bar=Get-UiControl $script:addressOwner 'FileSpacer Path Bar'
    $script:addressEdit=Get-UiControl $bar 'Edit'
    # SendInput queues Ctrl+L; a sent WM_SETTEXT can otherwise overtake it.
    Wait-Ui {[FileSpacerRegression.Native]::IsWindowVisible($script:addressEdit)-and[FileSpacerRegression.Native]::FocusedWindowInOwningThread($script:addressOwner)-eq$script:addressEdit} 'focused address editor after Ctrl+L'
    [FileSpacerRegression.Native]::SetText($script:addressEdit,$Text)
    Assert-Ui ([FileSpacerRegression.Native]::Text($script:addressEdit)-eq$Text) 'Submitted address text changed before Enter.'
    Write-Host "STEP: submitting address '$Text', Ctrl=$Control"
    [FileSpacerRegression.Native]::Keys($script:addressOwner,0x0D,$Control,$false)
}
function Reject-Address([string]$Text) {
    Submit-Address $Text
    $process=[uint32]0
    [void][FileSpacerRegression.Native]::GetWindowThreadProcessId($script:addressOwner,[ref]$process)
    $found=@{Window=[IntPtr]::Zero}
    Wait-Ui {
        $all=@([FileSpacerRegression.Native]::Top('#32770',[NullString]::Value,$process)|Where-Object{[FileSpacerRegression.Native]::IsWindowVisible($_)})
        if($all.Count-ne1){return $false}
        $found.Window=$all[0];return $true
    } 'address validation error'
    $script:dialog=$found.Window
    $texts=@([FileSpacerRegression.Native]::Children($script:dialog,'Static')|ForEach-Object{[FileSpacerRegression.Native]::Text($_)})
    Assert-Ui (@($texts|Where-Object{$_.Contains($Text)}).Count-eq1) 'Address error did not identify the submitted input.'
    [void][FileSpacerRegression.Native]::PostMessage($script:dialog,0x10,[IntPtr]::Zero,[IntPtr]::Zero)
    Wait-Ui {![FileSpacerRegression.Native]::IsWindow($script:dialog)} 'address error acknowledged'
    Wait-Ui {[FileSpacerRegression.Native]::IsWindowVisible($script:addressEdit)-and[FileSpacerRegression.Native]::Text($script:addressEdit)-eq$Text} 'failed address retained for correction'
    Assert-UiSelected $script:addressOwner 'keep.txt'
    $script:dialog=[IntPtr]::Zero
}
try {
    Initialize-Ui 'address-open' -FixtureParent $RunDirectory
    Set-UiPreference 'KeepSourceWindowOpen' 1
    $child=Join-Path $script:UiRoot 'child'
    [void][IO.Directory]::CreateDirectory($child)
    [IO.File]::WriteAllText((Join-Path $script:UiRoot 'keep.txt'),'keep')
    $links=New-Object -ComObject WScript.Shell
    $link=$links.CreateShortcut((Join-Path $script:UiRoot 'child.lnk'))
    $link.TargetPath=$child;$link.Save()
    $script:addressOwner=Open-UiFolder $script:UiRoot
    Use-UiView $script:addressOwner {param($view)$view.Select('keep.txt')}
    Reject-Address 'missing-folder'
    Reject-Address 'keep.txt'
    Submit-Address 'child'
    $target=Track-UiFolder $child
    Assert-Ui ([FileSpacerRegression.Native]::IsWindow($script:addressOwner)) 'Relative address unexpectedly closed its source.'
    Assert-UiSelected $script:addressOwner 'keep.txt'
    Close-UiFolder $target
    Submit-Address 'child.lnk'
    $target=Track-UiFolder $child
    Close-UiFolder $target
    Submit-Address $child $true
    $target=Track-UiFolder $child
    Wait-Ui {![FileSpacerRegression.Native]::IsWindow($script:addressOwner)} 'Ctrl address closes source after successful opening'
    Close-UiFolder $target
    Write-Host 'PASS address error retention, file rejection, relative and shortcut targets, source selection and Ctrl closure policy.'
} catch {$failure=$_;throw}
finally {
    if($script:dialog-ne[IntPtr]::Zero-and[FileSpacerRegression.Native]::IsWindow($script:dialog)){
        [void][FileSpacerRegression.Native]::PostMessage($script:dialog,0x10,[IntPtr]::Zero,[IntPtr]::Zero)
    }
    Stop-Ui $failure
}
