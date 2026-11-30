# Host snapshot contract; no VM, scheduled task or protected path is accessed.
param()
$ErrorActionPreference='Stop'
$source=Join-Path $PSScriptRoot 'Invoke-HyperVRunner.ps1'
$tokens=$null;$errors=$null
$ast=[Management.Automation.Language.Parser]::ParseFile($source,[ref]$tokens,[ref]$errors)
if($errors.Count){throw 'Runner source has parse errors.'}
$open=@($ast.FindAll({param($node)
    $node -is [Management.Automation.Language.AssignmentStatementAst] -and
    $node.Left -is [Management.Automation.Language.VariableExpressionAst] -and
    $node.Left.VariablePath.UserPath-eq'recordStream' -and
    $node.Right.Extent.Text -like '*[[]IO.File]::Open*'
},$true))
if($open.Count-ne1){throw 'Expected one snapshot stream opener in the runner.'}
$read=[scriptblock]::Create($open[0].Extent.Text+"`n"+'$recordStream')
$temporary=Join-Path $PSScriptRoot ('..\..\build\runner-snapshot-'+[guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($temporary)
$recordStream=$null;$reader=$null
try{
    $recordFile=Join-Path $temporary 'last-run.json'
    $replacement=Join-Path $temporary 'last-run.tmp'
    '{"State":"Running"}'|Set-Content -LiteralPath $recordFile -Encoding UTF8
    '{"State":"Complete","Status":"FAIL"}'|Set-Content -LiteralPath $replacement -Encoding UTF8
    $recordStream=& $read
    # Hold the real reader open across the protected controller's exact write.
    Move-Item -LiteralPath $replacement -Destination $recordFile -Force
    $reader=[IO.StreamReader]::new($recordStream)
    $previous=$reader.ReadToEnd()|ConvertFrom-Json
    $current=Get-Content -LiteralPath $recordFile -Raw|ConvertFrom-Json
    if($previous.State-ne'Running' -or $current.State-ne'Complete' -or $current.Status-ne'FAIL'){
        throw 'Snapshot replacement lost its previous bytes or its final failure status.'
    }
    Write-Host 'PASS: a held snapshot reader permits controller replacement and preserves the final failure status.'
}finally{
    if($reader){$reader.Dispose()}elseif($recordStream){$recordStream.Dispose()}
    foreach($file in @($recordFile,$replacement)){
        if(Test-Path -LiteralPath $file){Remove-Item -LiteralPath $file -Force}
    }
    Remove-Item -LiteralPath $temporary -Force
}
