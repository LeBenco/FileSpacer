# Test-Category: UI
param([string]$ProjectRoot=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..\..')).Path)
. (Join-Path $ProjectRoot 'tests\regression\common\EssentialUi.ps1')
Add-Type -Path (Join-Path $PSScriptRoot '..\28-apercu-affichage\ViewMenuUi.cs') -ReferencedAssemblies ([FileSpacerRegression.Native].Assembly.Location)
Add-Type -Path (Join-Path $PSScriptRoot 'KeyboardMenuUi.cs') -ReferencedAssemblies ([FileSpacerRegression.Native].Assembly.Location)
$failure=$null;$source=[IntPtr]::Zero;$before=@();$calling=[IntPtr]::Zero;$original=[IntPtr]::Zero
function Set-Layout([IntPtr]$Window,[IntPtr]$Layout){
    [FileSpacerMenuQualification.KeyboardUi]::Request($Window,$Layout)
    Wait-Ui {[FileSpacerMenuQualification.KeyboardUi]::Current($Window)-eq$Layout} 'native input-language request accepted' 0 3
}
function Open-KeyboardMenu {
    Activate-Ui $script:source
    Assert-Ui ([FileSpacerRegression.Native]::SetWindowPos($script:source,[IntPtr]::Zero,80,60,760,460,0x14)) 'Cannot prepare nonzero source geometry.'
    Wait-Ui {$bounds=[FileSpacerRegression.Native]::Bounds($script:source);return $bounds.Left-eq80-and$bounds.Top-eq60-and$bounds.Width-eq760-and$bounds.Height-eq460} 'source window has its nonzero qualification geometry'
    [FileSpacerRegression.Native]::Keys($script:source,0x79,$false,$false)
    Wait-Ui {$null-ne[FileSpacerViewMenuTests.MenuUi]::Active($script:source,$true,0)} 'native folder menu for keyboard qualification'
    $script:hostWindow=[FileSpacerViewMenuTests.MenuUi]::ItemHost($script:source)
    Assert-Ui ($script:hostWindow-ne[IntPtr]::Zero) 'Native menu host missing.'
    $sourceBounds=[FileSpacerRegression.Native]::Bounds($script:source);$ownerBounds=[FileSpacerRegression.Native]::Bounds($script:hostWindow)
    Assert-Ui ($sourceBounds.Left-eq$ownerBounds.Left-and$sourceBounds.Top-eq$ownerBounds.Top-and$sourceBounds.Right-eq$ownerBounds.Right-and$sourceBounds.Bottom-eq$ownerBounds.Bottom) 'Native menu owner geometry differs from the folder window.'
}
function Close-KeyboardMenu {
    $closedHost=$script:hostWindow
    if($null-ne[FileSpacerViewMenuTests.MenuUi]::Active($script:source,$true,0)){
        [FileSpacerViewMenuTests.MenuUi]::Escape($script:source)
    }
    Wait-Ui {[FileSpacerViewMenuTests.MenuUi]::ItemSource($closedHost)-eq[IntPtr]::Zero-and[FileSpacerRegression.Native]::GetForegroundWindow()-eq$script:source} 'native keyboard menu closed and acknowledged'
}
try {
    Initialize-Ui 'menu-owner-attributes' -FixtureParent $RunDirectory
    [IO.File]::WriteAllText((Join-Path $script:UiRoot 'keep.txt'),'keep')
    $script:source=Open-UiFolder $script:UiRoot 1
    Activate-Ui $script:source
    $before=@([FileSpacerMenuQualification.KeyboardUi]::Loaded());$calling=[FileSpacerMenuQualification.KeyboardUi]::Calling()
    $original=[FileSpacerMenuQualification.KeyboardUi]::Current($script:source)
    $alternatives=@($before|Where-Object{$_-ne$original})
    if(!$alternatives.Count){
        @{Kind='KeyboardPrerequisite';Reason='Two loaded Windows keyboard layouts are required.'}|ConvertTo-Json|Set-Content (Join-Path $RunDirectory 'blocked.json')
        throw 'BLOCKED: Two loaded Windows keyboard layouts are required.'
    }
    $alternate=$alternatives[0]
    Set-Layout $script:source $original
    Open-KeyboardMenu;Close-KeyboardMenu
    $processId=[uint32]0;[void][FileSpacerRegression.Native]::GetWindowThreadProcessId($script:source,[ref]$processId)
    $reused=$false;$observations=@()
    for($round=0;$round-lt2-and!$reused;$round++){
        $existing=@([FileSpacerRegression.Native]::Top('FileSpacer Item Menu Owner',[NullString]::Value,$processId))
        foreach($window in $existing){Set-Layout $window $original}
        Set-Layout $script:source $alternate
        Open-KeyboardMenu
        Assert-Ui ([FileSpacerMenuQualification.KeyboardUi]::Current($script:hostWindow)-eq$alternate) 'A menu used the previous caller keyboard layout.'
        $reused=$script:hostWindow-in$existing
        $observations+=[ordered]@{Round=$round;ExistingHosts=@($existing|ForEach-Object{$_.ToInt64()});Host=$script:hostWindow.ToInt64();Reused=$reused;SourceLayout=$alternate.ToInt64();ActualLayout=[FileSpacerMenuQualification.KeyboardUi]::Current($script:hostWindow).ToInt64();Bounds=[FileSpacerRegression.Native]::Bounds($script:hostWindow)}
        if($reused){
            Set-Layout $script:hostWindow $original
            $observations[-1]['SourceLayoutBeforeFinish']=[FileSpacerMenuQualification.KeyboardUi]::Current($script:source).ToInt64()
            $observations[-1]['MenuVisibleBeforeFinish']=$null-ne[FileSpacerViewMenuTests.MenuUi]::Active($script:source,$true,0)
            $observations[-1]['ForegroundBeforeFinish']=[FileSpacerRegression.Native]::GetForegroundWindow().ToInt64()
        }
        Close-KeyboardMenu
        if($reused){Assert-Ui ([FileSpacerMenuQualification.KeyboardUi]::Current($script:source)-eq$original) 'A keyboard layout selected inside the menu was lost on return to the folder.'}
    }
    Assert-Ui $reused 'The bounded menu lanes were not reused in the qualified sequence.'
    $observations|ConvertTo-Json -Depth 6|Set-Content (Join-Path $RunDirectory 'native-owner-attributes.json')
    Write-Host 'PASS native owner geometry, refreshed caller keyboard layout on a reused STA and in-menu input-language change preserved on return.'
}catch{$failure=$_;throw}
finally {
    try {
        if($source-ne[IntPtr]::Zero-and$original-ne[IntPtr]::Zero-and[FileSpacerRegression.Native]::IsWindow($source)){Set-Layout $source $original}
    } finally {
        try {Stop-Ui $failure}
        finally {
            if($calling-ne[IntPtr]::Zero){[FileSpacerMenuQualification.KeyboardUi]::RestoreCalling($calling)}
            if($before.Count){
                $after=@([FileSpacerMenuQualification.KeyboardUi]::Loaded())
                $delta=@(Compare-Object @($before|ForEach-Object{$_.ToInt64()}) @($after|ForEach-Object{$_.ToInt64()}))
                [ordered]@{Before=@($before|ForEach-Object{$_.ToInt64()});After=@($after|ForEach-Object{$_.ToInt64()});Restored=($delta.Count-eq0)}|ConvertTo-Json|Set-Content (Join-Path $RunDirectory 'keyboard-cleanup.json')
                Assert-Ui ($delta.Count-eq0) 'The loaded keyboard layout list changed.'
            }
        }
    }
}
