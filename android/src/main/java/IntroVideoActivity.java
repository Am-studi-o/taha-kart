/*
 * Taha Kart - a SuperTuxKart fork
 * Copyright (C) 2026 AM Studios
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 3 of the License, or (at your option) any later
 * version.
 */

package org.supertuxkart.stk;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Color;
import android.media.MediaPlayer;
import android.net.Uri;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.RelativeLayout;
import android.widget.VideoView;

/**
 * Plays the studio's own intro film once, full screen, before the game starts.
 *
 * The film is the approved one (letters, the hit at 4.6 s, the shine), so nothing
 * here draws it again: this is the file itself, with its own sound. Anything that
 * goes wrong - a device that will not decode it, a missing file, a player that
 * never reports back - starts the game straight away. The film is a greeting,
 * never a gate.
 */
public class IntroVideoActivity extends Activity
{
    private VideoView m_video;
    private boolean   m_done = false;
    private final Handler  m_handler = new Handler(Looper.getMainLooper());
    private final Runnable m_backstop = new Runnable()
    {
        @Override public void run() { startGame(); }
    };

    @Override
    protected void onCreate(Bundle saved)
    {
        super.onCreate(saved);
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN,
                             WindowManager.LayoutParams.FLAG_FULLSCREEN);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        RelativeLayout root = new RelativeLayout(this);
        root.setBackgroundColor(Color.BLACK);
        root.setOnClickListener(new View.OnClickListener()
        {
            @Override public void onClick(View v) { startGame(); }
        });

        m_video = new VideoView(this);
        RelativeLayout.LayoutParams lp = new RelativeLayout.LayoutParams(
                RelativeLayout.LayoutParams.MATCH_PARENT,
                RelativeLayout.LayoutParams.MATCH_PARENT);
        lp.addRule(RelativeLayout.CENTER_IN_PARENT);
        root.addView(m_video, lp);
        setContentView(root);

        Uri uri = Uri.parse("android.resource://" + getPackageName() + "/" + R.raw.am_intro);
        m_video.setVideoURI(uri);
        m_video.setOnPreparedListener(new MediaPlayer.OnPreparedListener()
        {
            @Override public void onPrepared(MediaPlayer mp)
            {
                mp.setLooping(false);
                m_video.start();
            }
        });
        m_video.setOnCompletionListener(new MediaPlayer.OnCompletionListener()
        {
            @Override public void onCompletion(MediaPlayer mp) { startGame(); }
        });
        m_video.setOnErrorListener(new MediaPlayer.OnErrorListener()
        {
            @Override public boolean onError(MediaPlayer mp, int what, int extra)
            {
                startGame();
                return true;
            }
        });

        // The film is seven seconds long; this is the backstop for a player that
        // reports neither completion nor an error.
        m_handler.postDelayed(m_backstop, 9000);
    }

    private void startGame()
    {
        if (m_done) return;
        m_done = true;
        m_handler.removeCallbacks(m_backstop);
        try
        {
            if (m_video != null) m_video.stopPlayback();
        }
        catch (Exception e) { }
        startActivity(new Intent(this, SuperTuxKartActivity.class));
        finish();
    }

    @Override
    protected void onPause()
    {
        super.onPause();
        // Going to the background during the film must not leave the player here.
        if (!m_done) startGame();
    }
}
