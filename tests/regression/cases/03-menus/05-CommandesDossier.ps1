# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $PSScriptRoot '..\..\common\EssentialUi.ps1')
Add-Type -Path (Join-Path $PSScriptRoot '..\28-apercu-affichage\ViewMenuUi.cs') -ReferencedAssemblies ([FileSpacerRegression.Native].Assembly.Location)
$failure=$null;$source=[IntPtr]::Zero;$properties=[IntPtr]::Zero
function Open-ItemMenu([switch]$FromAddress) {
    Activate-Ui $script:source
    if($FromAddress){
        # The address editor deliberately owns its keys; exercise the command while retaining its focus.
        [void][FileSpacerRegression.Native]::PostMessage($script:source,0x111,[IntPtr](Get-UiId 'IDM_PROXY_MENU'),[IntPtr]::Zero)
    }else{[FileSpacerRegression.Native]::Keys($script:source,0x79,$false,$false)}
    Wait-Ui {$script:popup=[FileSpacerViewMenuTests.MenuUi]::Active($script:source,$true,0);return $null-ne$script:popup} 'actual native folder menu'
    $script:hostWindow=[FileSpacerViewMenuTests.MenuUi]::ItemHost($script:source)
    $command=Get-UiId 'IDM_PROXY_BUTTON'
    $bars=@([FileSpacerRegression.Native]::Children($script:source,'ToolbarWindow32')|Where-Object{[FileSpacerRegression.Native]::Message($_,0x419,$command,0)-ge0})
    Assert-Ui ($bars.Count-eq1) 'Folder caption toolbar is ambiguous.'
    Assert-Ui ([FileSpacerViewMenuTests.MenuUi]::Alpha($bars[0])-eq255) 'The folder caption became visually inactive for its own menu.'
    Assert-Ui (([FileSpacerRegression.Native]::Message($bars[0],0x412,$command,0)-band2)-ne0) 'The folder menu button did not stay pressed.'
    $script:popup|ConvertTo-Json -Depth 6|Set-Content (Join-Path $RunDirectory ('folder-menu-'+[Guid]::NewGuid().ToString('N')+'.json'))
    return $script:popup
}
function Menu-Entry($Popup,[string]$Pattern) {
    $indices=@(for($i=0;$i-lt$Popup.Entries.Length;$i++){if($Popup.Entries[$i].Label.Replace('&','')-match$Pattern){$i}})
    Assert-Ui ($indices.Count-eq1) ('Native folder command missing or ambiguous: '+$Pattern)
    return $indices[0]
}
try {
    Initialize-Ui 'item-menu' -FixtureParent $RunDirectory
    Set-UiPreference 'KeepSourceWindowOpen' 1
    $child=Join-Path $script:UiRoot 'source'
    [void][IO.Directory]::CreateDirectory($child)
    [IO.File]::WriteAllText((Join-Path $child 'keep.txt'),'keep')
    $parent=Open-UiFolder $script:UiRoot 1
    Activate-Ui $parent
    Use-UiView $parent {param($view)$view.Select('source')}
    [FileSpacerRegression.Native]::Keys($parent,0x0D,$false,$false)
    $script:source=Track-UiFolder $child
    Use-UiView $script:source {param($view)$view.Select('keep.txt')}
    Activate-Ui $script:source
    [FileSpacerRegression.Native]::Keys($script:source,0x4C,$true,$false)
    $bar=Get-UiControl $script:source 'FileSpacer Path Bar'
    $address=Get-UiControl $bar 'Edit'
    Wait-Ui {[FileSpacerRegression.Native]::FocusedWindowInOwningThread($script:source)-eq$address} 'address focus before folder popup'
    $addressText=[FileSpacerRegression.Native]::Text($address)
    $popup=Open-ItemMenu -FromAddress
    $closedHost=$script:hostWindow
    [FileSpacerViewMenuTests.MenuUi]::Escape($script:source)
    Wait-Ui {[FileSpacerViewMenuTests.MenuUi]::ItemSource($closedHost)-eq[IntPtr]::Zero-and$null-eq[FileSpacerViewMenuTests.MenuUi]::Active($script:source,$true,0)-and[FileSpacerRegression.Native]::GetForegroundWindow()-eq$script:source} 'native popup cancellation and session cleanup'
    Assert-Ui ([FileSpacerRegression.Native]::FocusedWindowInOwningThread($script:source)-eq$address) 'Cancelling the folder menu stole editor focus.'
    Assert-Ui ([FileSpacerRegression.Native]::Text($address)-eq$addressText) 'Cancelling the folder menu changed address text.'
    Assert-UiSelected $script:source 'keep.txt'

    $popup=Open-ItemMenu -FromAddress
    $outsideHost=$script:hostWindow
    [FileSpacerViewMenuTests.MenuUi]::Outside($script:source)
    Wait-Ui {[FileSpacerViewMenuTests.MenuUi]::ItemSource($outsideHost)-eq[IntPtr]::Zero-and$null-eq[FileSpacerViewMenuTests.MenuUi]::Active($script:source,$true,0)-and[FileSpacerRegression.Native]::GetForegroundWindow()-eq$script:source} 'native popup cancellation by actual source caption click'
    Assert-Ui ([FileSpacerRegression.Native]::FocusedWindowInOwningThread($script:source)-eq$address) 'An outside caption click on the folder menu stole address focus.'
    Assert-Ui ([FileSpacerRegression.Native]::Text($address)-eq$addressText) 'An outside caption click changed address text.'
    Assert-UiSelected $script:source 'keep.txt'

    [FileSpacerRegression.Native]::Keys($script:source,0x1B,$false,$false)
    Wait-Ui {[FileSpacerRegression.Native]::FocusedWindowInOwningThread($script:source)-ne$address} 'address editor exited before native F10 shortcut'
    $popup=Open-ItemMenu
    [FileSpacerViewMenuTests.MenuUi]::Choose($popup,(Menu-Entry $popup '^(Renommer|Rename)\b'),$script:source)
    Wait-Ui {$focus=[FileSpacerRegression.Native]::FocusedWindowInOwningThread($script:source);return $focus-ne$address-and[FileSpacerRegression.Native]::Class($focus)-eq'Edit'-and[FileSpacerRegression.Native]::Text($focus)-eq'source'} 'folder caption rename editor'
    $rename=[FileSpacerRegression.Native]::FocusedWindowInOwningThread($script:source)
    $selection=[FileSpacerRegression.Native]::Message($rename,0xB0,0,0)
    Assert-Ui (($selection-band0xffff)-eq0-and(($selection-shr16)-band0xffff)-eq6) 'Folder rename did not select its complete name.'
    Wait-Ui {[FileSpacerRegression.Native]::GetForegroundWindow()-eq$rename} 'native popup rename editor foreground'
    [FileSpacerRegression.Native]::SetText($rename,'renamed')
    [FileSpacerRegression.Native]::Keys($rename,0x0D,$false,$false)
    $renamed=Join-Path $script:UiRoot 'renamed'
    Wait-Ui {[IO.Directory]::Exists($renamed)-and![IO.Directory]::Exists($child)-and@(Find-UiFolder $renamed).Count-eq1} 'native folder rename and canonical window identity'
    Assert-Ui ((Find-UiFolder $renamed)[0]-eq$script:source) 'Folder rename replaced its spatial window.'
    Assert-UiSelected $script:source 'keep.txt'

    $popup=Open-ItemMenu
    $copyHost=$script:hostWindow
    [FileSpacerViewMenuTests.MenuUi]::Choose($popup,(Menu-Entry $popup '^(Copier|Copy)$'),$script:source)
    Wait-Ui {[FileSpacerViewMenuTests.MenuUi]::ItemSource($copyHost)-eq[IntPtr]::Zero-and[FileSpacerRegression.Native]::GetForegroundWindow()-eq$script:source} 'native folder copy menu completed'
    # Reuse the menu apartment before another process requests its delayed OLE data.
    $popup=Open-ItemMenu
    $reusedHost=$script:hostWindow
    [FileSpacerViewMenuTests.MenuUi]::Escape($script:source)
    Wait-Ui {[FileSpacerViewMenuTests.MenuUi]::ItemSource($reusedHost)-eq[IntPtr]::Zero-and$null-eq[FileSpacerViewMenuTests.MenuUi]::Active($script:source,$true,0)} 'reused native menu cancelled'
    $destination=Join-Path $script:UiRoot 'destination'
    [void][IO.Directory]::CreateDirectory($destination)
    $pasteWindow=Open-UiFolder $destination 0
    Activate-Ui $pasteWindow
    Use-UiView $pasteWindow {param($view)$view.Focus()}
    [FileSpacerRegression.Native]::Keys($pasteWindow,0x56,$true,$false)
    $copied=Join-Path $destination 'renamed\keep.txt'
    Wait-Ui {[IO.File]::Exists($copied)} 'native folder copy/paste after menu closure and apartment reuse'
    Assert-Ui ([IO.File]::ReadAllText($copied)-ceq'keep') 'Native folder clipboard data changed its identity or contents.'
    Assert-Ui ([IO.File]::ReadAllText((Join-Path $renamed 'keep.txt'))-ceq'keep') 'Copy/paste modified the source folder.'
    Close-UiFolder $pasteWindow

    $popup=Open-ItemMenu
    [FileSpacerViewMenuTests.MenuUi]::Choose($popup,(Menu-Entry $popup '^(Propri\u00E9t\u00E9s|Properties)\b'),$script:source)
    Wait-Ui {
        $found=@([FileSpacerRegression.Native]::Top('#32770',[NullString]::Value,0)|Where-Object{
            [FileSpacerRegression.Native]::IsWindowVisible($_)-and[FileSpacerRegression.Native]::Text($_).Contains('renamed')-and
            @([FileSpacerRegression.Native]::Children($_,'SysTabControl32')).Count-gt0-and
            @(@([FileSpacerRegression.Native]::Children($_,'Static'))+@([FileSpacerRegression.Native]::Children($_,'Edit'))|Where-Object{[FileSpacerRegression.Native]::Text($_).Contains($script:UiRoot)}).Count-gt0
        })
        if($found.Count-ne1){return $false};$script:properties=$found[0];return $true
    } 'native property sheet for the exact renamed folder'
    Wait-Ui {[FileSpacerRegression.Native]::GetForegroundWindow()-eq$script:properties} 'native property sheet receives foreground without forced activation'
    Activate-Ui $parent
    [FileSpacerRegression.Native]::Keys($parent,0x4C,$true,$false)
    $parentBar=Get-UiControl $parent 'FileSpacer Path Bar'
    $parentEdit=Get-UiControl $parentBar 'Edit'
    Wait-Ui {[FileSpacerRegression.Native]::FocusedWindowInOwningThread($parent)-eq$parentEdit} 'other same-process folder responds while native properties are open'
    Assert-Ui ([FileSpacerRegression.Native]::IsWindow($script:properties)) 'Interacting with another folder dismissed its native property sheet.'
    [void][FileSpacerRegression.Native]::PostMessage($script:properties,0x10,[IntPtr]::Zero,[IntPtr]::Zero)
    Wait-Ui {![FileSpacerRegression.Native]::IsWindow($script:properties)} 'native property sheet closed'
    $script:properties=[IntPtr]::Zero
    Assert-UiSelected $script:source 'keep.txt'
    Close-UiFolder $script:source;Close-UiFolder $parent
    Write-Host 'PASS native folder menu ownership, caption state, cancellation/focus, exact rename, delayed native clipboard after menu reuse and native properties with another usable window.'
} catch {$failure=$_;throw}
finally {
    if($script:properties-ne[IntPtr]::Zero-and[FileSpacerRegression.Native]::IsWindow($script:properties)){[void][FileSpacerRegression.Native]::PostMessage($script:properties,0x10,[IntPtr]::Zero,[IntPtr]::Zero)}
    Stop-Ui $failure
}
