# Copy selected complete production function definitions, unchanged. The test
# supplies fail-closed implementations for unrelated SessionView functions.
BEGIN { header = 1; copying = 0; count = 0 }
header {
	if ($0 ~ /^PLACE_SDRAM_BSS SessionView sessionView/) {
		print "SessionView sessionView{};"
		header = 0
		next
	}
	print
	next
}
!copying && ($0 ~ /^SessionView::SessionView\(/ ||
             $0 ~ /^struct PendingAudioTrack \{/ ||
             $0 ~ /SessionView::(createNewAudioClip|insertAndResyncNewClip|resyncNewClip|createNewTrackForAudioClip|gridCreateAudioClipWithNewTrack|gridCreateClipInTrack|gridCloneClip|setupNewClip|copyClipName|createNewClip|gridCreateClip|gridTrackCount|gridTrackFromX|gridSelectClipForPulsing)\(/) {
	copying = 1
	++count
}
copying {
	print
	if ($0 ~ /^}/) copying = 0
}
END {
	if (copying || count != 16) {
		print "SessionView extraction changed; inspect required functions" > "/dev/stderr"
		exit 1
	}
}
